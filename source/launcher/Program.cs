// Program.cs: "AtlasVI Launcher.exe": one window at a time
using System; using System.Runtime.InteropServices; using System.Threading; using System.Windows.Forms;
[assembly: System.Reflection.AssemblyTitle("AtlasVI Launcher")]
[assembly: System.Reflection.AssemblyProduct("AtlasVI")]
[assembly: System.Reflection.AssemblyVersion("1.14.0.0")] // the same number as the editor's, kVersion in plugin\sculptor.cpp
namespace AtlasVI
{
    static class Program
    {
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindow(string c, string t); [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h); [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int n);
        static int Travel_(string list) // the screen of AtlasVI Travel; its answer is the exit code (see Travel.cs), 1000 = it could not be shown
        {
            try { string home = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'); Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException); /* a fault gives 1000 and the plugin asks in its plain way, no error window */ Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false); Paths p = Paths.Read(Paths.Default(home), home); string look = Units.Look(home); using (var w = new TravelWindow(System.IO.File.ReadAllLines(list), look.Length > 0 ? look : p.Look, p, list)) { Application.Run(w); return w.Answer; } } catch (Exception) { return 1000; }
        }
        [STAThread] static int Main(string[] a)
        {
            if (a.Length == 2 && a[0] == "--travel") return Travel_(a[1]);
            string home = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'); bool mine; using (var one = new Mutex(true, "AtlasVI launcher", out mine))
            {
                if (!mine) { IntPtr h = FindWindow(null, "AtlasVI"); if (h != IntPtr.Zero) { ShowWindow(h, 9); SetForegroundWindow(h); } return 0; }
                Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false); var w = new MainWindow(home, Paths.Default(home)); w.Follow(Application.ExecutablePath); Application.Run(w); GC.KeepAlive(one); return 0;
            }
        }
    }
}
