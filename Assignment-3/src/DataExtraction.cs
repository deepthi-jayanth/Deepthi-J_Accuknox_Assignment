using System;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using Aes_Example; 

namespace DataExtractionUnit
{
    class Program
    {
        public static void DataExtraction()
        {
            Console.WriteLine(Idiot.GetTextFromFocusedControl());
        }
    }

    public class Idiot
    {
        // Constants representing Windows message values for sending messages to controls.
        const uint WM_GETTEXT = 0x000D;          // Message to get text from a window/control.
        const uint WM_GETTEXTLENGTH = 0x000E;   // Message to get the text length of a window/control.
        const uint EM_GETSEL = 0x00B0;          // Message to get the selected text range in a control.

        /// <summary>
        /// Retrieves text from the currently focused control, along with additional information.
        /// </summary>
        /// <returns>A string containing highlighted text and related details.</returns>
        public static string GetTextFromFocusedControl()
        {
            try
            {
                // Get a handle to the currently active window.
                IntPtr activeWinPtr = GetForegroundWindow();
                
                // Get thread and process IDs for the active window.
                int activeThreadId = 0, processId;
                activeThreadId = GetWindowThreadProcessId(activeWinPtr, out processId);
                int currentThreadId = GetCurrentThreadId();

                // Attach input states between threads if they are different.
                if (activeThreadId != currentThreadId)
                {
                    AttachThreadInput(activeThreadId, currentThreadId, true);
                }

                // Get the handle of the currently focused control.
                IntPtr activeCtrlId = GetFocus();

                // Retrieve and return the highlighted text and additional details.
                return GetHighlightedText(activeCtrlId) + " " + activeWinPtr.ToString() + " " + activeThreadId + " " + processId + " " + currentThreadId + " " + activeCtrlId;
            }
            catch (Exception exp)
            {
                // Return error message if an exception occurs.
                return exp.Message;
            }
        }

        /// <summary>
        /// Retrieves the highlighted (selected) text from the specified control.
        /// </summary>
        /// <param name="handle">Handle of the control.</param>
        /// <returns>A string containing the highlighted text and related details.</returns>
        private static string GetHighlightedText(IntPtr handle)
        {
            // Get the length of the text in the control.
            int textLength = SendMessage(handle, WM_GETTEXTLENGTH, 0, IntPtr.Zero);
            if (textLength == 0)
            {
                return null;
            }

            // Retrieve the start and end positions of the selected text.
            int selStart, selEnd;
            SendMessage(handle, EM_GETSEL, out selStart, out selEnd);

            if (selStart == selEnd)
            {
                return null;
            }

            // Allocate a StringBuilder to hold the text.
            StringBuilder sb = new StringBuilder(textLength + 1);

            // Get the text from the control.
            SendMessage(handle, WM_GETTEXT, sb.Capacity, sb);

            // Extract the selected text based on the start and end positions.
            string highlightedText = sb.ToString().Substring(selStart, selEnd - selStart);

            // Print the highlighted text to the console (for debugging).
            Console.WriteLine(highlightedText);

            // Copy the encrypted highlighted text to the clipboard.
            Thread staThread = new Thread(() => Clipboard.SetText(Aes_Example.AesExample.textEcryption(highlightedText)));
            staThread.SetApartmentState(ApartmentState.STA);
            staThread.Start();
            staThread.Join();

            return highlightedText + " " + selStart + " " + selEnd + " " + textLength;
        }

        // DLL imports for interacting with the Windows API.

        [DllImport("user32.dll", CharSet = CharSet.Auto)]
        private static extern int SendMessage(IntPtr hWnd, uint Msg, int wParam, IntPtr lParam);

        [DllImport("user32.dll", CharSet = CharSet.Auto)]
        private static extern int SendMessage(IntPtr hWnd, uint Msg, int wParam, StringBuilder lParam);

        [DllImport("user32.dll", CharSet = CharSet.Auto)]
        private static extern int SendMessage(IntPtr hWnd, uint Msg, out int wParam, out int lParam);

        [DllImport("user32.dll", EntryPoint = "WindowFromPoint", CharSet = CharSet.Auto, ExactSpelling = true)]
        public static extern IntPtr WindowFromPoint(System.Drawing.Point pt);

        [DllImport("user32.dll", EntryPoint = "SendMessageW")]
        public static extern int SendMessageW([In] IntPtr hWnd, int Msg, int wParam, IntPtr lParam);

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
    }
}


/* 
This logic is to take care of CRLF characters (but doesn't work the intended way)
// Count the number of CRLF (\r\n) sequences in the highlighted text
// int crlfCount = highlightedText.Split(new[] { "\r\n" }, StringSplitOptions.None).Length - 1;
*/