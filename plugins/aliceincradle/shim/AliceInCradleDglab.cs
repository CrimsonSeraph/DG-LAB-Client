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

namespace AliceInCradleDglab
{
    // BepInEx 在 Application 静态构造期 AddComponent 插件，BepInEx_Manager 在首个场景加载时被销毁，
    // 组件收不到 Update。这里只挂 sceneLoaded，等场景就绪后由常驻驱动接管。
    [BepInPlugin("aliceincradle.dglab", "Alice in Cradle DGLAB", "0.1.0")]
    public class AliceInCradleDglabPlugin : BaseUnityPlugin
    {
        private static void OnSceneLoaded(Scene scene, LoadSceneMode mode)
        {
            AliceInCradleDriver.Ensure();
        }

        private void Awake()
        {
            SceneManager.sceneLoaded += OnSceneLoaded;
        }
    }

    // 常驻驱动：场景加载后创建（此时 DontDestroyOnLoad 生效），负责加载读取端并在 Update 里调 tick
    public class AliceInCradleDriver : MonoBehaviour
    {
        private const string kReaderFile = "aliceincradle_reader.dll";
        private const string kPortFile = "port.txt";

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate int StartDelegate(int port);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void TickDelegate();

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void StopDelegate();

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern IntPtr LoadLibraryW(string path);

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Ansi, BestFitMapping = false)]
        private static extern IntPtr GetProcAddress(IntPtr module, string name);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool FreeLibrary(IntPtr module);

        private static readonly ManualLogSource log_ = BepInEx.Logging.Logger.CreateLogSource("AliceInCradleDglab");
        private static GameObject driver_object_;

        internal static void Ensure()
        {
            if (driver_object_ != null)
            {
                return;
            }
            var go = new GameObject("AliceInCradleDglab");
            DontDestroyOnLoad(go);
            go.AddComponent<AliceInCradleDriver>();
            driver_object_ = go;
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
                string port_file = Path.Combine(dir, kPortFile);
                if (!File.Exists(port_file))
                {
                    log_.LogWarning("port.txt not found: " + port_file);
                    return;
                }
                int port;
                if (!int.TryParse(File.ReadAllText(port_file).Trim(), out port) || port <= 0)
                {
                    log_.LogWarning("invalid port in " + port_file);
                    return;
                }

                string reader_path = Path.Combine(dir, kReaderFile);
                module_ = LoadLibraryW(reader_path);
                if (module_ == IntPtr.Zero)
                {
                    log_.LogWarning("load reader failed: " + reader_path + " error=" + Marshal.GetLastWin32Error());
                    return;
                }
                IntPtr start_ptr = GetProcAddress(module_, "alice_reader_start");
                IntPtr tick_ptr = GetProcAddress(module_, "alice_reader_tick");
                IntPtr stop_ptr = GetProcAddress(module_, "alice_reader_stop");
                if (start_ptr == IntPtr.Zero || tick_ptr == IntPtr.Zero || stop_ptr == IntPtr.Zero)
                {
                    log_.LogWarning("reader exports missing");
                    FreeLibrary(module_);
                    module_ = IntPtr.Zero;
                    return;
                }

                var start = (StartDelegate)Marshal.GetDelegateForFunctionPointer(start_ptr, typeof(StartDelegate));
                tick_ = (TickDelegate)Marshal.GetDelegateForFunctionPointer(tick_ptr, typeof(TickDelegate));
                stop_ = (StopDelegate)Marshal.GetDelegateForFunctionPointer(stop_ptr, typeof(StopDelegate));
                started_ = start(port) == 1;
                if (!started_)
                {
                    log_.LogWarning("alice_reader_start failed, port=" + port);
                    return;
                }
                log_.LogInfo("aliceincradle reader started, port=" + port);
            }
            catch (Exception exception)
            {
                log_.LogError("shim init failed: " + exception);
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
                log_.LogError("reader tick failed: " + exception);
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
            if (module_ != IntPtr.Zero)
            {
                FreeLibrary(module_);
                module_ = IntPtr.Zero;
            }
        }
    }
}
