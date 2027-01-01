using System.Text;

namespace packetcache
{
    internal static class Utils
    {
        /// <summary>
        /// Compute the CRC32 checksum of some bytes
        /// </summary>
        public static byte[] Crc32(byte[] bytes, int byteCount)
        {
            return System.IO.Hashing.Crc32.Hash(new ReadOnlySpan<byte>(bytes, 0, byteCount));
        }

        /// <summary>
        /// Convert a stream into a string
        /// </summary>
        /// <param name="stream"></param>
        /// <returns></returns>
        public static string StreamToStr(MemoryStream stream)
        {
            return Encoding.UTF8.GetString(stream.GetBuffer(), 0, (int)stream.Length);
        }

        /// <summary>
        /// Covert a string into a stream
        /// </summary>
        public static void StrToStream(string str, MemoryStream stream)
        {
            int byte_count = Encoding.UTF8.GetByteCount(str);

            stream.Seek(0, SeekOrigin.Begin);
            stream.SetLength(byte_count);

            Encoding.UTF8.GetBytes(str, 0, str.Length, stream.GetBuffer(), 0);
        }
    }
}
