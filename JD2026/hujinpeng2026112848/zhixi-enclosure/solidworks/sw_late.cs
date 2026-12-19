using System;
using System.Runtime.InteropServices;

public static class SwLate
{
    const string CLSID_SLDWORKS = "b2f1524f-6cfe-4386-b472-ab1148dea4f1";

    [DllImport("ole32.dll")]
    static extern int CoCreateInstance(ref Guid clsid, IntPtr pUnkOuter, uint dwClsContext, ref Guid riid, out IntPtr ppv);

    [ComImport, Guid("00020400-0000-0000-C000-000000000046"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    interface IDispatch
    {
        [PreserveSig] int GetTypeInfoCount(out uint pctinfo);
        [PreserveSig] int GetTypeInfo(uint iTInfo, uint lcid, out IntPtr ppTInfo);
        [PreserveSig] int GetIDsOfNames(ref Guid riid, [MarshalAs(UnmanagedType.LPArray, ArraySubType = UnmanagedType.LPWStr)] string[] rgszNames, uint cNames, uint lcid, [Out, MarshalAs(UnmanagedType.LPArray)] int[] rgDispId);
        [PreserveSig] int Invoke(int dispIdMember, ref Guid riid, uint lcid, ushort wFlags,
            ref DISPPARAMS pDispParams, IntPtr pVarResult, IntPtr pExcepInfo, IntPtr puArgErr);
    }

    [StructLayout(LayoutKind.Sequential)]
    struct DISPPARAMS
    {
        public IntPtr rgvarg;
        public IntPtr rgdispidNamedArgs;
        public uint cArgs;
        public uint cNamedArgs;
    }

    public class RefInt
    {
        public int Value;
        public RefInt(int v) { Value = v; }
    }

    public static IntPtr CreateApp()
    {
        Guid clsid = new Guid(CLSID_SLDWORKS);
        Guid iid = new Guid("00020400-0000-0000-C000-000000000046");
        IntPtr p;
        int hr = CoCreateInstance(ref clsid, IntPtr.Zero, 5, ref iid, out p);
        if (hr != 0) throw new COMException("CoCreateInstance failed hr=0x" + hr.ToString("X8"), hr);
        return p;
    }

    static void ZeroMem(IntPtr p, int byts) { for (int i = 0; i < byts; i++) Marshal.WriteByte(p, i, 0); }

    static void FillVariant(IntPtr pv, object a, IntPtr[] bstrs, IntPtr[] refBufs, int idx)
    {
        if (a is RefInt)
        {
            IntPtr buf = Marshal.AllocCoTaskMem(4);
            refBufs[idx] = buf;
            Marshal.WriteInt32(buf, 0, ((RefInt)a).Value);
            Marshal.WriteInt16(pv, 0, 0x4003);
            Marshal.WriteIntPtr(pv, 8, buf);
        }
        else if (a is int) { Marshal.WriteInt16(pv, 0, 3); Marshal.WriteInt32(pv, 8, (int)a); }
        else if (a is bool) { Marshal.WriteInt16(pv, 0, 11); Marshal.WriteInt16(pv, 8, (short)(((bool)a) ? -1 : 0)); }
        else if (a is double) { Marshal.WriteInt16(pv, 0, 5); Marshal.WriteInt64(pv, 8, BitConverter.DoubleToInt64Bits((double)a)); }
        else if (a is string)
        {
            IntPtr b = Marshal.StringToBSTR((string)a);
            bstrs[idx] = b;
            Marshal.WriteInt16(pv, 0, 8);
            Marshal.WriteIntPtr(pv, 8, b);
        }
        else if (a is IntPtr) { Marshal.WriteInt16(pv, 0, 9); Marshal.WriteIntPtr(pv, 8, (IntPtr)a); }
        else if (a == null) { Marshal.WriteInt16(pv, 0, 9); Marshal.WriteIntPtr(pv, 8, IntPtr.Zero); }
        else throw new ArgumentException("unsupported arg type: " + a.GetType().FullName);
    }

    static int InvokeCore(IntPtr dispPtr, string name, ushort flags, object[] args, out object result, out string errInfo)
    {
        result = null;
        errInfo = "";
        IDispatch d = (IDispatch)Marshal.GetTypedObjectForIUnknown(dispPtr, typeof(IDispatch));
        int[] ids = new int[1];
        Guid g = Guid.Empty;
        int hr = d.GetIDsOfNames(ref g, new[] { name }, 1, 0, ids);
        if (hr != 0) { errInfo = "GetIDsOfNames failed hr=0x" + hr.ToString("X8"); return hr; }

        int n = args == null ? 0 : args.Length;
        IntPtr vars = Marshal.AllocCoTaskMem(Math.Max(n, 1) * 24);
        ZeroMem(vars, Math.Max(n, 1) * 24);
        IntPtr[] bstrs = new IntPtr[n];
        IntPtr[] refBufs = new IntPtr[n];
        IntPtr pvRes = Marshal.AllocCoTaskMem(24); ZeroMem(pvRes, 24);
        IntPtr pEx = Marshal.AllocCoTaskMem(512); ZeroMem(pEx, 512);
        DISPPARAMS dp = new DISPPARAMS();
        dp.rgvarg = vars;
        dp.cArgs = (uint)n;
        dp.cNamedArgs = 0;
        dp.rgdispidNamedArgs = IntPtr.Zero;

        try
        {
            for (int j = 0; j < n; j++)
            {
                int ai = n - 1 - j;
                FillVariant(new IntPtr(vars.ToInt64() + j * 24), args[ai], bstrs, refBufs, ai);
            }
            if (flags == 4)
            {
                IntPtr named = Marshal.AllocCoTaskMem(4);
                Marshal.WriteInt32(named, -3);
                dp.rgdispidNamedArgs = named;
                dp.cNamedArgs = 1;
            }
            hr = d.Invoke(ids[0], ref g, 0, flags, ref dp, pvRes, pEx, IntPtr.Zero);
            if (hr != 0) { errInfo = "Invoke " + name + " failed hr=0x" + hr.ToString("X8"); return hr; }

            ushort vt = (ushort)Marshal.ReadInt16(pvRes);
            switch (vt)
            {
                case 0: result = null; break;
                case 2: result = (int)Marshal.ReadInt16(pvRes, 8); break;
                case 3: result = Marshal.ReadInt32(pvRes, 8); break;
                case 4: result = (double)BitConverter.ToSingle(BitConverter.GetBytes(Marshal.ReadInt32(pvRes, 8)), 0); break;
                case 5: result = BitConverter.Int64BitsToDouble(Marshal.ReadInt64(pvRes, 8)); break;
                case 8:
                    IntPtr bp = Marshal.ReadIntPtr(pvRes, 8);
                    result = bp == IntPtr.Zero ? null : Marshal.PtrToStringBSTR(bp);
                    break;
                case 9:
                case 13:
                    result = Marshal.ReadIntPtr(pvRes, 8);
                    break;
                case 11:
                    result = Marshal.ReadInt16(pvRes, 8) != 0;
                    break;
                default:
                    errInfo = "unhandled variant type 0x" + vt.ToString("X4") + " for " + name;
                    return -1;
            }
            return 0;
        }
        finally
        {
            for (int i = 0; i < n; i++)
            {
                if (bstrs[i] != IntPtr.Zero) Marshal.FreeBSTR(bstrs[i]);
                if (refBufs[i] != IntPtr.Zero)
                {
                    if (args[i] is RefInt) ((RefInt)args[i]).Value = Marshal.ReadInt32(refBufs[i]);
                    Marshal.FreeCoTaskMem(refBufs[i]);
                }
            }
            if (dp.rgdispidNamedArgs != IntPtr.Zero) Marshal.FreeCoTaskMem(dp.rgdispidNamedArgs);
            Marshal.FreeCoTaskMem(vars);
            Marshal.FreeCoTaskMem(pvRes);
            Marshal.FreeCoTaskMem(pEx);
        }
    }

    static void ThrowIf(int hr, string errInfo, string name)
    {
        if (hr != 0) throw new COMException(errInfo + " / " + name, hr);
    }

    public static string CallString(IntPtr disp, string name, params object[] args)
    {
        object r; string e; int hr = InvokeCore(disp, name, 1, args, out r, out e); ThrowIf(hr, e, name); return r as string;
    }
    public static int CallInt(IntPtr disp, string name, params object[] args)
    {
        object r; string e; int hr = InvokeCore(disp, name, 1, args, out r, out e); ThrowIf(hr, e, name); return r == null ? 0 : Convert.ToInt32(r);
    }
    public static bool CallBool(IntPtr disp, string name, params object[] args)
    {
        object r; string e; int hr = InvokeCore(disp, name, 1, args, out r, out e); ThrowIf(hr, e, name); return r != null && Convert.ToBoolean(r);
    }
    public static IntPtr CallDisp(IntPtr disp, string name, params object[] args)
    {
        object r; string e; int hr = InvokeCore(disp, name, 1, args, out r, out e); ThrowIf(hr, e, name); return r == null ? IntPtr.Zero : (IntPtr)r;
    }
    public static void CallVoid(IntPtr disp, string name, params object[] args)
    {
        object r; string e; int hr = InvokeCore(disp, name, 1, args, out r, out e); ThrowIf(hr, e, name);
    }
    public static int GetInt(IntPtr disp, string name)
    {
        object r; string e; int hr = InvokeCore(disp, name, 2, null, out r, out e); ThrowIf(hr, e, name); return r == null ? 0 : Convert.ToInt32(r);
    }
    public static bool GetBool(IntPtr disp, string name)
    {
        object r; string e; int hr = InvokeCore(disp, name, 2, null, out r, out e); ThrowIf(hr, e, name); return r != null && Convert.ToBoolean(r);
    }
    public static string GetString(IntPtr disp, string name)
    {
        object r; string e; int hr = InvokeCore(disp, name, 2, null, out r, out e); ThrowIf(hr, e, name); return r as string;
    }
    public static void Put(IntPtr disp, string name, object value)
    {
        object r; string e; int hr = InvokeCore(disp, name, 4, new[] { value }, out r, out e); ThrowIf(hr, e, name);
    }
    public static void Release(IntPtr p) { if (p != IntPtr.Zero) Marshal.Release(p); }
}
