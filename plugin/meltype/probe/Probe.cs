// SPDX-License-Identifier: LGPL-2.1-or-later
using System;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

public static unsafe class Probe
{
    private static bool RoundTrip(string value) =>
        Encoding.UTF8.GetString(Encoding.UTF8.GetBytes(value)) == value;

    [UnmanagedCallersOnly(EntryPoint = "meltype_p0b_sync_probe")]
    public static int Sync(byte* output, int capacity)
    {
        try
        {
            string version = RuntimeInformation.FrameworkDescription;
            if (output == null || !RoundTrip(version + "入力")) return -1;
            byte[] bytes = Encoding.UTF8.GetBytes(version + "\0");
            if (capacity < bytes.Length) return -2;
            bytes.AsSpan().CopyTo(new Span<byte>(output, capacity));
            return 0;
        }
        catch { return -3; }
    }

    // A zero return transfers ownership of state to exactly one callback.
    [UnmanagedCallersOnly(EntryPoint = "meltype_p0b_async_probe")]
    public static int Start(delegate* unmanaged<byte*, nint, void> callback, nint state)
    {
        if (callback == null) return -1;
        try
        {
            var worker = new Thread(() =>
            {
                bool ok = false;
                try
                {
                    GC.Collect();
                    ok = RoundTrip("非同期");
                }
                catch { }
                ReadOnlySpan<byte> message = ok ? "OK\0"u8 : "managed worker failed\0"u8;
                fixed (byte* ptr = message) callback(ptr, state);
            }) { IsBackground = true };
            worker.Start();
            return 0;
        }
        catch { return -2; }
    }
}
