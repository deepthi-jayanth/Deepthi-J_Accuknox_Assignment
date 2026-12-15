using System;
using System.Net;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

using Aes_Example;

namespace WebSocketServerUnit
{
    public class WebSocketServerClass
    {
        public static void ReceiveMessageFromClient()
        {
            string ip = "127.0.0.1";
            int port = 5432;
            var server = new TcpListener(IPAddress.Parse(ip), port);

            server.Start();
            Console.WriteLine("Server has started on {0}:{1}, Waiting for a connection…", ip, port);

            TcpClient client = server.AcceptTcpClient();
            Console.WriteLine("A client connected.");

            NetworkStream stream = client.GetStream();

            // enter to an infinite cycle to handle every change in stream
            while (true)
            {
                while (!stream.DataAvailable) ;
                while (client.Available < 3) ; // match against "get"

                byte[] bytes = new byte[client.Available];
                stream.Read(bytes, 0, bytes.Length);
                string s = Encoding.UTF8.GetString(bytes);
                Console.WriteLine(s);

                // WebSocket handshake
                if (Regex.IsMatch(s, "^GET", RegexOptions.IgnoreCase))
                {
                    Console.WriteLine("=====Handshaking from client=====\n{0}", s);

                    string swk = Regex.Match(s, "Sec-WebSocket-Key: (.*)").Groups[1].Value.Trim();
                    string swka = swk + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
                    byte[] swkaSha1 = SHA1.Create().ComputeHash(Encoding.UTF8.GetBytes(swka));
                    string swkaSha1Base64 = Convert.ToBase64String(swkaSha1);

                    byte[] response = Encoding.UTF8.GetBytes(
                        "HTTP/1.1 101 Switching Protocols\r\n" +
                        "Connection: Upgrade\r\n" +
                        "Upgrade: websocket\r\n" +
                        "Sec-WebSocket-Accept: " + swkaSha1Base64 + "\r\n\r\n");

                    stream.Write(response, 0, response.Length);
                }
                // Handle WebSocket frames
                else
                {
                    bool fin = (bytes[0] & 0b10000000) != 0,
                         mask = (bytes[1] & 0b10000000) != 0; // Client should mask frames
                    int opcode = bytes[0] & 0b00001111; // Expecting 1 - text message
                    ulong offset = 2;
                    ulong msglen = (ulong)(bytes[1] & 0b01111111);

                    // Check for extended payloads
                    if (msglen == 126)
                    {
                        msglen = (ulong)BitConverter.ToUInt16(new byte[] { bytes[3], bytes[2] }, 0);
                        offset = 4;
                    }
                    else if (msglen == 127)
                    {
                        msglen = BitConverter.ToUInt64(new byte[] { bytes[9], bytes[8], bytes[7], bytes[6], bytes[5], bytes[4], bytes[3], bytes[2] }, 0);
                        offset = 10;
                    }

                    if (msglen == 0)
                    {
                        Console.WriteLine("msglen == 0");
                    }
                    else if (mask)
                    {
                        byte[] decoded = new byte[msglen];
                        byte[] masks = new byte[4] { bytes[offset], bytes[offset + 1], bytes[offset + 2], bytes[offset + 3] };
                        offset += 4;

                        for (ulong i = 0; i < msglen; ++i)
                            decoded[i] = (byte)(bytes[offset + i] ^ masks[i % 4]);

                        string text = Encoding.UTF8.GetString(decoded);
                        Console.WriteLine("{0}", text);
                        if (text == "ping")
                        {
                            SendPongToClient(stream); // Respond with pong
                        }
                        else
                        {
                            Thread staThread = new Thread(() => Clipboard.SetText(Aes_Example.AesExample.textEcryption(text)));
                            staThread.SetApartmentState(ApartmentState.STA);
                            staThread.Start();
                            staThread.Join();
                            SendMessageToClient(stream);
                        }
                    }
                    else
                    {
                        Console.WriteLine("mask bit not set");
                    }

                    Console.WriteLine();
                }
            }
        }

        public static void SendPongToClient(NetworkStream stream)
        {
            string pongMessage = "pong";
            byte[] pongBytes = Encoding.UTF8.GetBytes(pongMessage);

            byte[] frame = new byte[2 + pongBytes.Length];
            frame[0] = 0b10000001; // FIN + text frame opcode
            frame[1] = (byte)pongBytes.Length; // No masking for server-to-client
            Buffer.BlockCopy(pongBytes, 0, frame, 2, pongBytes.Length);

            stream.Write(frame, 0, frame.Length);
            Console.WriteLine("Sent to client: pong");
        }

        // Send message back to the client (proper WebSocket frame)
        public static void SendMessageToClient(NetworkStream stream)
        {
            string clipboardText = "";
            Thread staThread = new Thread(() =>
            {
                if (System.Windows.Forms.Clipboard.ContainsText())
                {
                    clipboardText = System.Windows.Forms.Clipboard.GetText();
                    Console.WriteLine("Clipboard text: " + clipboardText);
                }
            });
            staThread.SetApartmentState(ApartmentState.STA);
            staThread.Start();
            staThread.Join();
            string decodedText = Aes_Example.AesExample.textDecryption(clipboardText);

            byte[] messageBytes = Encoding.UTF8.GetBytes(decodedText);
            int messageLength = messageBytes.Length;

            byte[] frame;

            if (messageLength <= 125)
            {
                frame = new byte[2 + messageLength];
                frame[0] = 0b10000001; // FIN + text frame opcode
                frame[1] = (byte)messageLength; // No masking for server-to-client
            }
            else if (messageLength <= 65535)
            {
                frame = new byte[4 + messageLength];
                frame[0] = 0b10000001; // FIN + text frame opcode
                frame[1] = 126; // Extended payload
                frame[2] = (byte)((messageLength >> 8) & 0xFF);
                frame[3] = (byte)(messageLength & 0xFF);
            }
            else
            {
                frame = new byte[10 + messageLength];
                frame[0] = 0b10000001; // FIN + text frame opcode
                frame[1] = 127; // Extended payload
                byte[] lengthBytes = BitConverter.GetBytes((ulong)messageLength);
                Array.Reverse(lengthBytes); // Convert to network byte order
                Buffer.BlockCopy(lengthBytes, 0, frame, 2, 8);
            }

            Buffer.BlockCopy(messageBytes, 0, frame, frame.Length - messageLength, messageLength);

            stream.Write(frame, 0, frame.Length);
            Console.WriteLine("Sent to client: {0}", decodedText);
        }
    }
}