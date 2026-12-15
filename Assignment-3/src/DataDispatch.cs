using System;
using System.Diagnostics;
using System.Windows;
using System.Drawing;
using System.Windows.Forms;
using System.Threading;
using System.Text;
using System.Runtime.InteropServices;
using Aes_Example;

namespace DataDispatchUnit
{
    static class Notepad
    {
        #region Imports
        // Importing required Windows API functions for interacting with controls and windows.

        [DllImport("user32.dll")]
        public static extern IntPtr FindWindowEx(IntPtr hwndParent, IntPtr hwndChildAfter, string lpszClass, string lpszWindow);

        [DllImport("User32.dll")]
        private static extern int SendMessage(IntPtr hWnd, int uMsg, int wParam, string lParam);

        [DllImport("user32.dll", CharSet = CharSet.Auto)]
        private static extern int SendMessage(IntPtr hWnd, uint Msg, int wParam, IntPtr lParam);

        [DllImport("user32.dll", CharSet = CharSet.Auto)]
        private static extern int SendMessage(IntPtr hWnd, uint Msg, int wParam, StringBuilder lParam);

        [DllImport("user32.dll", CharSet = CharSet.Auto)]
        private static extern int SendMessage(IntPtr hWnd, uint Msg, out int wParam, out int lParam);

        [DllImport("user32.dll", EntryPoint = "WindowFromPoint", CharSet = CharSet.Auto, ExactSpelling = true)]
        public static extern IntPtr WindowFromPoint(System.Drawing.Point pt);

        [DllImport("user32.dll", EntryPoint = "SendMessageW")]
        public static extern int SendMessageW([InAttribute] System.IntPtr hWnd, int Msg, int wParam, IntPtr lParam);

        [DllImport("user32.dll", CharSet = CharSet.Auto, ExactSpelling = true)]
        internal static extern IntPtr GetForegroundWindow();

        [DllImport("user32.dll", CharSet = CharSet.Auto, ExactSpelling = true)]
        internal static extern IntPtr GetFocus();

        [DllImport("user32.dll", CharSet = CharSet.Auto, SetLastError = true)]
        internal static extern int GetWindowThreadProcessId(IntPtr handle, out int processId);

        [DllImport("user32", CharSet = CharSet.Ansi, SetLastError = true, ExactSpelling = true)]
        internal static extern int AttachThreadInput(int idAttach, int idAttachTo, bool fAttach);

        [DllImport("kernel32.dll")]
        internal static extern int GetCurrentThreadId();

        const int WM_SETTEXT = 0x000C;      // Windows Message Fromat to set text in a control.
        const int EM_SETSEL = 0x000B1;      // Windows Message Fromat to set the selection range in a control.
        const int WM_GETFONT = 0x0031;      // Windows Message Fromat to get the font of a control.
        const int EM_GETSEL = 0x000B0;      // Windows Message Fromat to get the selection range in a control.
        const int EM_REPLACESEL = 0x000C2;  // Windows Message Fromat to replace selected text in a control.
        #endregion

        /// <summary>
        /// Sends the specified text to the currently focused control.
        /// </summary>
        /// <param name="text">The text to send to the focused control.</param>
        public static void SendText(string text)
        {
            // Get the handle of the currently active window.
            IntPtr activeWinPtr = GetForegroundWindow();

            // Get the thread and process IDs for the active window.
            int activeThreadId = 0, processId;
            activeThreadId = GetWindowThreadProcessId(activeWinPtr, out processId);

            // Get the ID of the current thread.
            int currentThreadId = GetCurrentThreadId();

            // Attach input states between threads if they are different.
            if (activeThreadId != currentThreadId)
            {
                _ = AttachThreadInput(activeThreadId, currentThreadId, true);
            }

            // Get the handle of the currently focused control.
            IntPtr activeCtrlId = GetFocus();

            // Basic Logging for debugging.
            Console.WriteLine(text);
            Console.WriteLine(text.Length);
            Console.WriteLine(activeWinPtr.ToString() + " " + activeThreadId + " " + processId + " " + currentThreadId + " " + activeCtrlId);

            // Send each character of the text to the focused control.
            foreach (char c in text)
            {
                SendMessage(activeCtrlId, EM_REPLACESEL, 1, c.ToString());
            }
        }
    }

    class Program
    {
        /// <summary>
        /// Retrieves text from the clipboard, decrypts it, and sends it to the active control.
        /// </summary>
        [STAThread]
        public static void DataDispatch()
        {
            string clipboardText = "";

            // Create a thread to access the clipboard (requires STA thread).
            Thread staThread = new Thread(() =>
            {
                if (System.Windows.Forms.Clipboard.ContainsText())
                {
                    // Retrieve text from the clipboard.
                    clipboardText = System.Windows.Forms.Clipboard.GetText();
                    Console.WriteLine("Clipboard text: " + clipboardText);
                }
            });
            staThread.SetApartmentState(ApartmentState.STA);
            staThread.Start();
            staThread.Join();

            // Decrypt the clipboard text using AES decryption.
            string decodedText = Aes_Example.AesExample.textDecryption(clipboardText);

            // Send the decrypted text to the active control.
            Notepad.SendText(decodedText);
        }
    }
}

/* 

Information:
------------ 

1. Clipboard API exist in two classes, System.Windows.Clipboard and System.Windows.Forms.Clipboard.
2. Here I used System.Windows.Forms.Clipboard.
3. References to Methods on left: https://learn.microsoft.com/en-us/dotnet/api/system.windows.clipboard?view=windowsdesktop-8.0

Keypoints:
----------

1. SendMessage(activeCtrlId, WM_SETTEXT, 0, text); // use it in the worst-case scenerio
2. Check https://learn.microsoft.com/en-us/windows/win32/controls/edit-controls-text-operations#handling-wordwrap-and-line-breaks to handle CRLF in windows notepad.
3. In notepad, CRLF is single unit but CR LF is two units in notepad++
4. WM_SETTEXT works but EM_REPLACESEL doesn't work in notepad++
5. Fallback solution is to send one char at each time

Usage:
------ 

int selStart, selEnd; // probably redundant. remove later
SendMessage(activeCtrlId, EM_GETSEL, out selStart, out selEnd); // probably redundant. remove later
SendMessage(activeCtrlId, EM_SETSEL, selStart, selEnd); // probably redundant. remove later
SendMessage(activeCtrlId, EM_REPLACESEL, 1, encodedText);
*/