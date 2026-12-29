// Bin.cs: a folder goes to the Recycle Bin without Windows' own window: Windows tells how far it is, and the launcher shows it
using System; using System.IO; using System.Runtime.InteropServices; using System.Threading;
namespace AtlasVI
{
    public static class Bin
    {
        public const string TooBig = "It does not fit into the Recycle Bin.";
        [ComImport, Guid("3ad05575-8857-4850-9277-11b85bdb8e09")] class Operation { }
        [ComImport, Guid("43826d1e-e718-42ee-bc55-a1e261c37bfe"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IItem { void BindToHandler(IntPtr a, ref Guid b, ref Guid c, out IntPtr d); void GetParent(out IItem p); void GetDisplayName(uint kind, out IntPtr name); void GetAttributes(uint mask, out uint a); void Compare(IItem o, uint hint, out int r); }
        [ComImport, Guid("947aab5f-0a5c-4c13-b4d6-4bf7836fc9f8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IOperation
        {
            void Advise(ISink s, out uint cookie); void Unadvise(uint cookie); void SetOperationFlags(uint f); void SetProgressMessage([MarshalAs(UnmanagedType.LPWStr)] string m); void SetProgressDialog(IntPtr d); void SetProperties(IntPtr p); void SetOwnerWindow(IntPtr w); void ApplyPropertiesToItem(IntPtr i); void ApplyPropertiesToItems(IntPtr i);
            void RenameItem(IItem i, [MarshalAs(UnmanagedType.LPWStr)] string n, ISink s); void RenameItems(IntPtr i, [MarshalAs(UnmanagedType.LPWStr)] string n); void MoveItem(IItem i, IItem to, [MarshalAs(UnmanagedType.LPWStr)] string n, ISink s); void MoveItems(IntPtr i, IItem to); void CopyItem(IItem i, IItem to, [MarshalAs(UnmanagedType.LPWStr)] string n, ISink s); void CopyItems(IntPtr i, IItem to);
            void DeleteItem(IItem i, ISink s); void DeleteItems(IntPtr i); void NewItem(IItem to, uint a, [MarshalAs(UnmanagedType.LPWStr)] string n, [MarshalAs(UnmanagedType.LPWStr)] string t, ISink s); [PreserveSig] int PerformOperations(); void GetAnyOperationsAborted([MarshalAs(UnmanagedType.Bool)] out bool a);
        }
        [ComImport, Guid("04b0f1a7-9490-44bc-96e1-4296a31252e2"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ISink
        {
            [PreserveSig] int StartOperations(); [PreserveSig] int FinishOperations(int r); [PreserveSig] int PreRenameItem(uint f, IntPtr i, IntPtr n); [PreserveSig] int PostRenameItem(uint f, IntPtr i, IntPtr n, int r, IntPtr o); [PreserveSig] int PreMoveItem(uint f, IntPtr i, IntPtr to, IntPtr n); [PreserveSig] int PostMoveItem(uint f, IntPtr i, IntPtr to, IntPtr n, int r, IntPtr o);
            [PreserveSig] int PreCopyItem(uint f, IntPtr i, IntPtr to, IntPtr n); [PreserveSig] int PostCopyItem(uint f, IntPtr i, IntPtr to, IntPtr n, int r, IntPtr o); [PreserveSig] int PreDeleteItem(uint f, IntPtr i); [PreserveSig] int PostDeleteItem(uint f, IntPtr i, int r, IntPtr o); [PreserveSig] int PreNewItem(uint f, IntPtr to, IntPtr n); [PreserveSig] int PostNewItem(uint f, IntPtr to, IntPtr n, IntPtr t, uint a, int r, IntPtr o);
            [PreserveSig] int UpdateProgress(uint of, uint n); [PreserveSig] int ResetTimer(); [PreserveSig] int PauseTimer(); [PreserveSig] int ResumeTimer();
        }
        [DllImport("shell32.dll", CharSet = CharSet.Unicode, PreserveSig = false)] static extern void SHCreateItemFromParsingName(string path, IntPtr bind, ref Guid kind, out IItem item);
        sealed class Sink : ISink
        {
            public Action<float> Part; public bool Big; public string To = "";
            public int StartOperations() { return 0; } public int FinishOperations(int r) { return 0; } public int PreRenameItem(uint f, IntPtr i, IntPtr n) { return 0; } public int PostRenameItem(uint f, IntPtr i, IntPtr n, int r, IntPtr o) { return 0; } public int PreMoveItem(uint f, IntPtr i, IntPtr to, IntPtr n) { return 0; } public int PostMoveItem(uint f, IntPtr i, IntPtr to, IntPtr n, int r, IntPtr o) { return 0; }
            public int PreCopyItem(uint f, IntPtr i, IntPtr to, IntPtr n) { return 0; } public int PostCopyItem(uint f, IntPtr i, IntPtr to, IntPtr n, int r, IntPtr o) { return 0; } public int PreNewItem(uint f, IntPtr to, IntPtr n) { return 0; } public int PostNewItem(uint f, IntPtr to, IntPtr n, IntPtr t, uint a, int r, IntPtr o) { return 0; }
            public int PreDeleteItem(uint f, IntPtr i) { if ((f & 0x80) != 0) return 0; Big = true; return unchecked((int)0x80004004); } // Windows would delete it for good: not here, never without asking
            public int PostDeleteItem(uint f, IntPtr i, int r, IntPtr o) { if (o != IntPtr.Zero) try { IntPtr s; ((IItem)Marshal.GetObjectForIUnknown(o)).GetDisplayName(0x80058000, out s); To = Marshal.PtrToStringUni(s); Marshal.FreeCoTaskMem(s); } catch (Exception) { } return 0; }
            public int UpdateProgress(uint of, uint n) { if (Part != null && of > 0) Part(Math.Min(1f, n / (float)of)); return 0; } public int ResetTimer() { return 0; } public int PauseTimer() { return 0; } public int ResumeTimer() { return 0; }
        }
        public static string LastTo = ""; // where in the bin it lies now
        public static string Throw(string folder, Action<float> part) // "" = it is in the bin
        {
            int r = 0; bool no = false; var sink = new Sink { Part = part }; Exception bad = null;
            var t = new Thread(() =>
            {
                try
                {
                    var o = (IOperation)new Operation(); Guid kind = typeof(IItem).GUID; IItem item; SHCreateItemFromParsingName(folder, IntPtr.Zero, ref kind, out item); uint c;
                    o.SetOperationFlags(0x4 | 0x10 | 0x400 | 0x40 | 0x80000 | 0x20000000); // silent, no questions, no error windows, with undo, into the bin, a real undo record
                    o.Advise(sink, out c); o.DeleteItem(item, null); r = o.PerformOperations(); o.GetAnyOperationsAborted(out no); o.Unadvise(c); Marshal.FinalReleaseComObject(item); Marshal.FinalReleaseComObject(o);
                }
                catch (Exception e) { bad = e; }
            }); t.SetApartmentState(ApartmentState.STA); t.Start(); t.Join(); LastTo = sink.To;
            if (!Directory.Exists(folder)) return ""; if (sink.Big) return TooBig; return "Windows could not move it to the Recycle Bin. Is something in its folder open? (" + (bad != null ? bad.Message : "0x" + r.ToString("X8")) + ")";
        }
    }
}
