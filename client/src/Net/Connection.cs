using System.Collections.Concurrent;
using System.Net;
using System.Net.Sockets;
using System.Text;

namespace Agon.Net;

/// <summary>Co se stalo na spojení. Vzniká ve vláknech spojení, zpracuje se v hlavním vlákně.</summary>
public abstract record NetEvent(Connection Source);
public sealed record NetConnected(Connection Source) : NetEvent(Source);
public sealed record NetConnectFailed(Connection Source, string Reason) : NetEvent(Source);
public sealed record NetLine(Connection Source, string Line) : NetEvent(Source);
public sealed record NetInvalid(Connection Source, string Reason) : NetEvent(Source);
public sealed record NetClosed(Connection Source, string Reason) : NetEvent(Source);

/// <summary>
/// Jedno spojení TCP se serverem, jen přes <see cref="System.Net.Sockets"/>.
///
/// Připojení a čtení běží ve vlastním vlákně, zápis v dalším, takže hlavní vlákno (UI)
/// nikdy nečeká na síť. Vše, co se na spojení stane, jde jako <see cref="NetEvent"/> do
/// fronty, kterou hlavní vlákno vybírá. Každé spojení slouží jen jednomu pokusu o připojení;
/// nový pokus = nový objekt, takže události starého spojení se dají poznat a zahodit.
/// </summary>
public sealed class Connection
{
    private readonly ConcurrentQueue<NetEvent> _events;
    private readonly BlockingCollection<byte[]> _outbox = new();
    private readonly object _lock = new();
    private Socket? _socket;
    private bool _closed;

    public Connection(ConcurrentQueue<NetEvent> events) => _events = events;

    /// <summary>Spustí připojení na pozadí. Výsledek přijde jako NetConnected/NetConnectFailed.</summary>
    public void Start(string host, int port, TimeSpan timeout)
    {
        var thread = new Thread(() => Run(host, port, timeout))
        {
            IsBackground = true,
            Name = "agon-net-read",
        };
        thread.Start();
    }

    /// <summary>Zařadí řádek k odeslání (bez '\n'). Po zavření se tiše zahodí.</summary>
    public void Send(string line)
    {
        try
        {
            if (!_outbox.IsAddingCompleted) _outbox.Add(Encoding.ASCII.GetBytes(line + "\n"));
        }
        catch (InvalidOperationException)
        {
            // fronta se mezitím uzavřela, spojení končí
        }
    }

    /// <summary>
    /// Zavře spojení. Když <paramref name="flush"/>, nejdřív se pokusí odeslat, co je ve frontě
    /// (např. QUIT); nečeká na to, dopíše to vlákno zápisu.
    /// </summary>
    public void Close(bool flush = false)
    {
        lock (_lock)
        {
            if (_closed) return;
            _closed = true;
        }
        _outbox.CompleteAdding();
        if (!flush) ShutdownSocket();
        // Při flush zavře socket vlákno zápisu, až frontu vyprázdní
    }

    private void ShutdownSocket()
    {
        Socket? s;
        lock (_lock) s = _socket;
        if (s is null) return;
        try { s.Shutdown(SocketShutdown.Both); } catch (Exception) { /* už zavřený */ }
        try { s.Close(); } catch (Exception) { /* už zavřený */ }
    }

    private bool Closed
    {
        get { lock (_lock) return _closed; }
    }

    private void Post(NetEvent e)
    {
        _events.Enqueue(e);
    }

    // ---- Vlákno čtení ----

    private void Run(string host, int port, TimeSpan timeout)
    {
        Socket socket;
        try
        {
            socket = ConnectSocket(host, port, timeout);
        }
        catch (Exception e)
        {
            Post(new NetConnectFailed(this, Describe(e)));
            return;
        }

        lock (_lock)
        {
            if (_closed)
            {
                socket.Close();
                return;
            }
            _socket = socket;
        }

        Post(new NetConnected(this));
        new Thread(WriteLoop) { IsBackground = true, Name = "agon-net-write" }.Start();
        ReadLoop(socket);
    }

    private static Socket ConnectSocket(string host, int port, TimeSpan timeout)
    {
        var deadline = DateTime.UtcNow + timeout;
        IPAddress[] addresses = IPAddress.TryParse(host, out var literal)
            ? [literal]
            : Dns.GetHostAddresses(host);
        if (addresses.Length == 0) throw new SocketException((int)SocketError.HostNotFound);

        Exception? last = null;
        foreach (var address in addresses.OrderBy(a => a.AddressFamily == AddressFamily.InterNetwork ? 0 : 1))
        {
            var left = deadline - DateTime.UtcNow;
            if (left <= TimeSpan.Zero) break;

            var socket = new Socket(address.AddressFamily, SocketType.Stream, ProtocolType.Tcp)
            {
                NoDelay = true,
            };
            try
            {
                var task = socket.ConnectAsync(new IPEndPoint(address, port));
                if (task.Wait(left) && socket.Connected) return socket;
                last = new TimeoutException("vypršel čas na připojení");
            }
            catch (AggregateException e)
            {
                last = e.InnerException ?? e;
            }
            catch (Exception e)
            {
                last = e;
            }
            socket.Close();
        }
        throw last ?? new TimeoutException("vypršel čas na připojení");
    }

    private void ReadLoop(Socket socket)
    {
        var framer = new LineFramer();
        var buffer = new byte[4096];
        string reason = "server ukončil spojení";
        try
        {
            while (true)
            {
                int n = socket.Receive(buffer);
                if (n == 0) break;
                List<string> lines;
                try
                {
                    lines = framer.Feed(buffer.AsSpan(0, n));
                }
                catch (ProtocolException e)
                {
                    Post(new NetInvalid(this, e.Message));
                    Close();
                    return;
                }
                foreach (var line in lines) Post(new NetLine(this, line));
            }
        }
        catch (Exception e)
        {
            reason = Describe(e);
        }

        if (!Closed) Post(new NetClosed(this, reason));
        Close();
    }

    // ---- Vlákno zápisu ----

    private void WriteLoop()
    {
        Socket? socket;
        lock (_lock) socket = _socket;
        if (socket is null) return;
        try
        {
            foreach (var data in _outbox.GetConsumingEnumerable())
            {
                int sent = 0;
                while (sent < data.Length) sent += socket.Send(data, sent, data.Length - sent, SocketFlags.None);
            }
        }
        catch (Exception)
        {
            // Chybu zápisu ohlásí čtení (spojení spadlo), sem nepatří
        }
        ShutdownSocket();
    }

    private static string Describe(Exception e) => e switch
    {
        SocketException { SocketErrorCode: SocketError.ConnectionRefused } => "server odmítl spojení",
        SocketException { SocketErrorCode: SocketError.HostNotFound or SocketError.NoData } => "adresu serveru nelze najít",
        SocketException { SocketErrorCode: SocketError.TimedOut } => "vypršel čas na připojení",
        SocketException { SocketErrorCode: SocketError.ConnectionReset } => "spojení bylo přerušeno",
        SocketException { SocketErrorCode: SocketError.NetworkUnreachable or SocketError.HostUnreachable } => "síť je nedostupná",
        SocketException s => $"chyba sítě ({s.SocketErrorCode})",
        TimeoutException => "vypršel čas na připojení",
        ObjectDisposedException => "spojení bylo zavřeno",
        _ => e.Message,
    };
}
