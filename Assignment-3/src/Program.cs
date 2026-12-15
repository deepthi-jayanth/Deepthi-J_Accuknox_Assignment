using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using DataExtractionUnit;
using DataDispatchUnit;
using WebSocketServerUnit;

namespace Integrated_v0
{
    // Helper class for importing registering and unregistering hotkeys API functionss
    public static class HotKeyHelper
    {
        [DllImport("user32.dll", SetLastError = true)]
        public static extern bool RegisterHotKey(IntPtr hWnd, int id, uint fsModifiers, uint vk);

        [DllImport("user32.dll", SetLastError = true)]
        public static extern bool UnregisterHotKey(IntPtr hWnd, int id);
    }

    // Constants for hotkey modifiers and messages
    public static class HotKeyConstants
    {
        public const int WM_HOTKEY = 0x0312;
        public const uint MOD_SHIFT = 0x0004;
        public const uint MOD_CONTROL = 0x0002;
        public const uint MOD_ALT = 0x0001;
    }

    class Program
    {
        [STAThread]
        static void Main()
        {
            Console.WriteLine("Starting program...");

            // Start the WebSocket server in a background thread
            Thread webSocketThread = new Thread(WebSocketServerClass.ReceiveMessageFromClient);
            webSocketThread.IsBackground = true;
            webSocketThread.Start();

            // Initialize and run the application with the hotkey listener
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new HotKeyListener());
        }

        // Form class to listen for hotkey events
        class HotKeyListener : Form
        {
            public HotKeyListener()
            {
                // Register hotkeys: Shift+Ctrl+Alt+E
                if (!HotKeyHelper.RegisterHotKey(this.Handle, 1, HotKeyConstants.MOD_SHIFT | HotKeyConstants.MOD_CONTROL | HotKeyConstants.MOD_ALT, (uint)Keys.E))
                    Console.WriteLine("Failed to register hotkey: Shift+Ctrl+Alt+E");
                
                // // Register hotkeys: Shift+Ctrl+Alt+R
                if (!HotKeyHelper.RegisterHotKey(this.Handle, 2, HotKeyConstants.MOD_SHIFT | HotKeyConstants.MOD_CONTROL | HotKeyConstants.MOD_ALT, (uint)Keys.R))
                    Console.WriteLine("Failed to register hotkey: Shift+Ctrl+Alt+R");
            }

            // Override WndProc to handle hotkey messages
            protected override void WndProc(ref Message m)
            {
                if (m.Msg == HotKeyConstants.WM_HOTKEY)
                {
                    switch (m.WParam.ToInt32())
                    {
                        case 1: // Hotkey 1 pressed (Shift + Ctrl + Alt + E)
                            DataExtractionUnit.Program.DataExtraction();
                            break;
                        case 2: // Hotkey 2 pressed (Shift + Ctrl + Alt + R)
                            DataDispatchUnit.Program.DataDispatch();
                            break;
                    }
                }
                base.WndProc(ref m);
            }

            // Unregister hotkeys when the form is closed
            protected override void OnFormClosed(FormClosedEventArgs e)
            {
                HotKeyHelper.UnregisterHotKey(this.Handle, 1);
                HotKeyHelper.UnregisterHotKey(this.Handle, 2);
                base.OnFormClosed(e);
            }

            // Override SetVisibleCore to make the form invisible
            protected override void SetVisibleCore(bool value)
            {
                base.SetVisibleCore(false);
            }
        }
    }
}