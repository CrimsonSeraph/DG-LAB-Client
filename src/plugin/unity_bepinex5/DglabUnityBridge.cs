// Copyright (c) 2026 CrimsonSeraph(ltyy.leoyu@gmail.com)
// SPDX-License-Identifier: GPL-3.0-only

using System;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using BepInEx;
using BepInEx.Logging;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace DglabUnityBridge
{
    // BepInEx 在 Application 静态构造期 AddComponent 插件，BepInEx_Manager 在首个场景加载时被销毁，
    // 插件组件收不到 Update。这里只挂 sceneLoaded，场景就绪后由常驻驱动接管。
    [BepInPlugin("dglab.unitybridge", "DGLAB Unity Bridge", "0.1.0")]
    public class DglabUnityBridgePlugin : BaseUnityPlugin
    {
        private static void OnSceneLoaded(Scene scene, LoadSceneMode mode)
        {
            DglabUnityBridgeDriver.Ensure();
        }

        private void Awake()
        {
            SceneManager.sceneLoaded += OnSceneLoaded;
        }
    }

    // 通用驱动：读取 bridge.json 描述的读取项，加载通用读取端并在 Update 里调 tick
    public class DglabUnityBridgeDriver : MonoBehaviour
    {
        private const string kSpecFile = "bridge.json";

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate int StartDelegate(string specPath);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void TickDelegate();

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void StopDelegate();

        private static readonly bool is_windows_ = Path.DirectorySeparatorChar == '\\';
        private static readonly bool is_macos_ = !is_windows_ && Directory.Exists("/System/Library/Frameworks");

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern IntPtr LoadLibraryW(string path);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern IntPtr GetProcAddress(IntPtr module, string name);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool FreeLibrary(IntPtr module);

        [DllImport("libdl.so.2", EntryPoint = "dlopen")]
        private static extern IntPtr DlopenLinux(string filename, int flags);

        [DllImport("libdl.so.2", EntryPoint = "dlsym")]
        private static extern IntPtr DlsymLinux(IntPtr handle, string symbol);

        [DllImport("libdl.so.2", EntryPoint = "dlclose")]
        private static extern int DlcloseLinux(IntPtr handle);

        [DllImport("libdl.dylib", EntryPoint = "dlopen")]
        private static extern IntPtr DlopenMac(string filename, int flags);

        [DllImport("libdl.dylib", EntryPoint = "dlsym")]
        private static extern IntPtr DlsymMac(IntPtr handle, string symbol);

        [DllImport("libdl.dylib", EntryPoint = "dlclose")]
        private static extern int DlcloseMac(IntPtr handle);

        private static readonly ManualLogSource log_ = BepInEx.Logging.Logger.CreateLogSource("DglabUnityBridge");
        private static GameObject driver_object_;

        internal static void Ensure()
        {
            if (driver_object_ != null)
            {
                return;
            }
            var go = new GameObject("DglabUnityBridge");
            DontDestroyOnLoad(go);
            go.AddComponent<DglabUnityBridgeDriver>();
            driver_object_ = go;
        }

        private static IntPtr OpenLibrary(string path)
        {
            if (is_windows_)
            {
                return LoadLibraryW(path);
            }
            return is_macos_ ? DlopenMac(path, 2) : DlopenLinux(path, 2);
        }

        private static IntPtr FindExport(IntPtr module, string name)
        {
            if (is_windows_)
            {
                return GetProcAddress(module, name);
            }
            return is_macos_ ? DlsymMac(module, name) : DlsymLinux(module, name);
        }

        private static void CloseLibrary(IntPtr module)
        {
            if (module == IntPtr.Zero)
            {
                return;
            }
            if (is_windows_)
            {
                FreeLibrary(module);
            }
            else if (is_macos_)
            {
                DlcloseMac(module);
            }
            else
            {
                DlcloseLinux(module);
            }
        }

        private static string ReaderFileName()
        {
            if (is_windows_)
            {
                return "dglab_unity_reader.dll";
            }
            return is_macos_ ? "dglab_unity_reader.dylib" : "dglab_unity_reader.so";
        }

        private IntPtr module_ = IntPtr.Zero;
        private TickDelegate tick_;
        private StopDelegate stop_;
        private bool started_;

        private void Awake()
        {
            try
            {
                string dir = Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location);
                string spec_path = Path.Combine(dir, kSpecFile);
                if (!File.Exists(spec_path))
                {
                    log_.LogWarning("bridge.json not found: " + spec_path);
                    return;
                }
                string reader_path = Path.Combine(dir, ReaderFileName());
                module_ = OpenLibrary(reader_path);
                if (module_ == IntPtr.Zero)
                {
                    log_.LogWarning("load reader failed: " + reader_path);
                    return;
                }
                IntPtr start_ptr = FindExport(module_, "dglab_unity_bridge_start");
                IntPtr tick_ptr = FindExport(module_, "dglab_unity_bridge_tick");
                IntPtr stop_ptr = FindExport(module_, "dglab_unity_bridge_stop");
                if (start_ptr == IntPtr.Zero || tick_ptr == IntPtr.Zero || stop_ptr == IntPtr.Zero)
                {
                    log_.LogWarning("reader exports missing");
                    CloseLibrary(module_);
                    module_ = IntPtr.Zero;
                    return;
                }
                var start = (StartDelegate)Marshal.GetDelegateForFunctionPointer(start_ptr, typeof(StartDelegate));
                tick_ = (TickDelegate)Marshal.GetDelegateForFunctionPointer(tick_ptr, typeof(TickDelegate));
                stop_ = (StopDelegate)Marshal.GetDelegateForFunctionPointer(stop_ptr, typeof(StopDelegate));
                started_ = start(spec_path) == 1;
                if (!started_)
                {
                    log_.LogWarning("dglab_unity_bridge_start failed: " + spec_path);
                    return;
                }
                log_.LogInfo("DGLAB Unity Bridge started");
            }
            catch (Exception exception)
            {
                log_.LogError("bridge init failed: " + exception);
            }
        }

        private void Update()
        {
            if (!started_ || tick_ == null)
            {
                return;
            }
            try
            {
                tick_();
            }
            catch (Exception exception)
            {
                started_ = false;
                log_.LogError("bridge tick failed: " + exception);
            }
        }

        private void OnDestroy()
        {
            try
            {
                if (started_ && stop_ != null)
                {
                    stop_();
                }
            }
            catch (Exception)
            {
            }
            started_ = false;
            CloseLibrary(module_);
            module_ = IntPtr.Zero;
        }
    }
}
