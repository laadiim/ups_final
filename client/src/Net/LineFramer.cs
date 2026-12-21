using System.Text;

namespace Agon.Net;

/// <summary>
/// Dělí proud bajtů ze spojení na řádky (§1). Řádek je ukončen '\n' (tolerováno i "\r\n"),
/// smí mít nejvýš 1024 bajtů včetně ukončení a obsahovat jen tisknutelné ASCII.
/// Porušení vyhodí <see cref="ProtocolException"/>; framer pak už nepoužívat.
/// </summary>
public sealed class LineFramer
{
    private readonly byte[] _line = new byte[Fields.MaxLineBytes];
    private int _length;

    /// <summary>Přidá přijatá data a vrátí řádky, které jsou celé.</summary>
    public List<string> Feed(ReadOnlySpan<byte> data)
    {
        var lines = new List<string>();
        foreach (byte b in data)
        {
            if (b == (byte)'\n')
            {
                int len = _length;
                if (len > 0 && _line[len - 1] == (byte)'\r') len--;
                if (len > 0) lines.Add(Encoding.ASCII.GetString(_line, 0, len)); // prázdné řádky se ignorují
                _length = 0;
                continue;
            }

            // '\r' smí být jen těsně před '\n'; ostatní znaky jen tisknutelné ASCII
            if (b != (byte)'\r' && (b < 0x20 || b > 0x7E))
                throw new ProtocolException($"netisknutelný znak 0x{b:x2}");
            if (_length > 0 && _line[_length - 1] == (byte)'\r')
                throw new ProtocolException("znak '\\r' uprostřed řádku");

            // Místo pro '\n' musí zbýt: řádek i s ukončením má nejvýš 1024 B
            if (_length >= Fields.MaxLineBytes - 1)
                throw new ProtocolException("řádek je delší než 1024 bajtů");
            _line[_length++] = b;
        }
        return lines;
    }
}
