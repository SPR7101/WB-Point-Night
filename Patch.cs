using System;
using System.IO;
using System.Text;
using System.Drawing;
using System.Drawing.Imaging;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Windows.Forms;

static class Patch {
    const int Start = 0x371545, End = 0x37367a;
    const string Title = "WB Point Night · 1130";

    static Stream Resource(string name) {
        return typeof(Patch).Assembly.GetManifestResourceStream(name);
    }

    static IEnumerable<string[]> Rows(string name, int fields) {
        using (var reader = new StreamReader(Resource(name))) {
            string line;
            while ((line = reader.ReadLine()) != null)
                yield return line.Split(new char[]{' '}, fields);
        }
    }

    static string Hash(byte[] bytes) {
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "").ToLowerInvariant();
    }

    // Flutter snapshot integers end with a signed, biased byte.
    static int ReadWord(BinaryReader reader) {
        int value = 0;
        for (int shift = 0; shift <= 28; shift += 7) {
            int b = reader.ReadByte();
            if (b >= 128) return value | ((b - 192) << shift);
            value |= b << shift;
        }
        throw new InvalidDataException("Flutter word");
    }

    static void WriteWord(Stream stream, int x) {
        while (x < -64 || x >= 64) {
            stream.WriteByte((byte)(x & 127));
            x >>= 7;
        }
        stream.WriteByte((byte)(x + 192));
    }

    static int Hex(string s, int i) {
        return Convert.ToInt32(s.Substring(i * 2, 2), 16);
    }

    static void Palette(byte[] data) {
        var changes = new Dictionary<int,string[]>();
        foreach (var row in Rows("colors.txt", 6)) changes.Add(int.Parse(row[0]), row);
        using (var reader = new BinaryReader(new MemoryStream(data, Start, End - Start)))
        using (var output = new MemoryStream()) {
            for (int i = 0; i < 238; i++) {
                output.Write(reader.ReadBytes(3), 0, 3);
                string[] row;
                changes.TryGetValue(i, out row);
                for (int c = -1; c < 3; c++) {
                    int low = ReadWord(reader), high = ReadWord(reader);
                    if (row != null && c >= 0) {
                        double old = BitConverter.Int64BitsToDouble(((long)high << 32) | (uint)low);
                        if (Math.Round(old * 255) != Hex(row[1], c))
                            throw new InvalidDataException("RGB " + i);
                        var bytes = BitConverter.GetBytes(Hex(row[2], c) / 255.0);
                        // Preserve the total serialized size using subpixel rounding.
                        if (row[c+3] != "-")
                            for (int j = 0; j < 4; j++) bytes[j] = (byte)Hex(row[c+3], j);
                        low = BitConverter.ToInt32(bytes, 0);
                        high = BitConverter.ToInt32(bytes, 4);
                    }
                    WriteWord(output, low);
                    WriteWord(output, high);
                }
            }
            if (output.Length != End - Start || reader.BaseStream.Position != End - Start)
                throw new InvalidDataException("Flutter table size");
            output.ToArray().CopyTo(data, Start);
        }
    }

    static byte[] Icon(byte[] data, string path) {
        var text = Encoding.UTF8.GetString(data);
        if (path.EndsWith("/wb_pvz_logo_with_name.svg"))
            text = text.Replace("fill=\"black\"", "fill=\"white\"");
        foreach (var pair in new[]{"474752 ECECF6","4A4A59 DFE1F1","323232 DFE1EA",
                                    "242424 F1F2FA","A73AFD C280FF","BBB7C9 89869F","6B6B7C BCBED1"})
            text = text.Replace("#" + pair.Substring(0,6), "#" + pair.Substring(7));
        return Encoding.UTF8.GetBytes(text);
    }

    // Remove only near-white pixels connected to the illustration's edge.
    static byte[] Scanner(byte[] data) {
        using (var input = new MemoryStream(data))
        using (var original = new Bitmap(input))
        using (var image = new Bitmap(original))
        using (var output = new MemoryStream()) {
            int w = image.Width, h = image.Height;
            var queue = new Queue<Point>();
            var seen = new bool[w,h];
            Action<int,int> visit = (x,y) => {
                if (x < 0 || y < 0 || x >= w || y >= h || seen[x,y]) return;
                seen[x,y] = true;
                var p = image.GetPixel(x,y);
                int min = Math.Min(p.R, Math.Min(p.G,p.B));
                if (p.A != 0 && min < 218) return;
                int alpha = Math.Max(0, 250 - min) * p.A / 32;
                image.SetPixel(x,y,Color.FromArgb(alpha,p));
                queue.Enqueue(new Point(x,y));
            };
            for (int x=0; x<w; x++) { visit(x,0); visit(x,h-1); }
            for (int y=0; y<h; y++) { visit(0,y); visit(w-1,y); }
            while (queue.Count > 0) {
                var p = queue.Dequeue();
                visit(p.X-1,p.Y); visit(p.X+1,p.Y);
                visit(p.X,p.Y-1); visit(p.X,p.Y+1);
            }
            image.Save(output, ImageFormat.Png);
            return output.ToArray();
        }
    }

    static void Apply(string source, string destination) {
        if (Directory.Exists(destination) || File.Exists(destination))
            throw new IOException("Выберите новое имя. Путь уже занят.\n" + destination);
        var parent = Directory.GetParent(destination);
        if (parent == null || !parent.Exists) throw new DirectoryNotFoundException(destination);
        string temp = Path.Combine(parent.FullName, ".night-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(temp);
        try {
            foreach (var row in Rows("files.txt", 3)) {
                string name = row[2];
                var bytes = File.ReadAllBytes(Path.Combine(source, name));
                if (Hash(bytes) != row[0])
                    throw new InvalidDataException("Нужен оригинал WB Point 1130. Отличается файл\n" + name);
                if (row[1] != "-") {
                    if (name == "data/app.so") Palette(bytes);
                    else if (row[1] == "png") bytes = Scanner(bytes);
                    else bytes = Icon(bytes, name);
                    if (row[1] != "png" && Hash(bytes) != row[1])
                        throw new InvalidDataException("Ошибка проверки темы\n" + name);
                }
                string path = Path.Combine(temp, name);
                Directory.CreateDirectory(Path.GetDirectoryName(path));
                File.WriteAllBytes(path, bytes);
            }
            using (var launcher = Resource("WB-Night.exe"))
            using (var file = File.Create(Path.Combine(temp, "WB-Night.exe"))) launcher.CopyTo(file);
            Directory.Move(temp, destination);
        } catch {
            Directory.Delete(temp, true);
            throw;
        }
    }

    [STAThread]
    static int Main(string[] args) {
        bool gui = args.Length == 0;
        try {
            if (gui) {
                Application.EnableVisualStyles();
                using (var open = new OpenFileDialog())
                using (var save = new SaveFileDialog()) {
                    open.Title = "Выберите установленный WB_PVZ.exe версии 1130";
                    open.Filter = "WB Point|WB_PVZ.exe";
                    if (open.ShowDialog() != DialogResult.OK) return 1;
                    save.Title = "Укажите имя НОВОЙ папки для тёмной копии";
                    save.InitialDirectory = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
                    save.FileName = "WB-Point-Night";
                    save.AddExtension = false;
                    if (save.ShowDialog() != DialogResult.OK) return 1;
                    args = new[]{Path.GetDirectoryName(open.FileName),save.FileName};
                }
            }
            if (args.Length != 2) throw new ArgumentException("NightPatch.exe SOURCE DESTINATION");
            Apply(Path.GetFullPath(args[0]), Path.GetFullPath(args[1]));
            if (gui) MessageBox.Show("Копия готова в папке\n" + args[1] +
                "\n\nWB_PVZ.exe — тёмная тема.\nWB-Night.exe — тема с экранной коррекцией.\nПеред работой проверьте QR и печать.", Title);
            return 0;
        } catch (Exception e) {
            if (gui) MessageBox.Show(e.Message, Title, MessageBoxButtons.OK, MessageBoxIcon.Error);
            else Console.Error.WriteLine(e.Message);
            return 2;
        }
    }
}
