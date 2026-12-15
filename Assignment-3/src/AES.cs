using System;
using System.IO;
using System.Security.Cryptography;

namespace Aes_Example
{
    public class AesExample
    {
        // Static byte arrays for key and initialization vector (IV)
        private static byte[] keyBytes = new byte[32]; // 256-bit key
        private static byte[] ivBytes = new byte[16];  // 128-bit IV

        // Base64-encoded Key and IV strings for encryption and decryption
        private static string Key;
        private static string IV;

        // Static constructor to initialize Key and IV with random values
        static AesExample()
        {
            // Generate cryptographically secure random bytes for Key and IV
            using (RNGCryptoServiceProvider rngCryptoServiceProvider = new RNGCryptoServiceProvider())
            {
                rngCryptoServiceProvider.GetBytes(keyBytes); // Fill keyBytes with random 256 bits of data
                rngCryptoServiceProvider.GetBytes(ivBytes);  // Fill ivBytes with random 128 bits of data
            }

            // Convert byte arrays to Base64-encoded strings
            Key = Convert.ToBase64String(keyBytes);
            IV = Convert.ToBase64String(ivBytes);
        }

        /// <summary>
        /// Encrypts the given plain text using AES encryption.
        /// </summary>
        /// <param name="plainText">The plaintext to encrypt.</param>
        /// <returns>Base64-encoded encrypted text.</returns>
        public static string textEcryption(string plainText)
        {
            if (Key == null || IV == null)
            {
                throw new InvalidOperationException("Key and IV must be initialized.");
            }

            // Convert Base64-encoded Key and IV back to byte arrays
            byte[] keyBytes = Convert.FromBase64String(Key);
            byte[] ivBytes = Convert.FromBase64String(IV);

            // Encrypt the plaintext
            byte[] encryptedText = EncryptStringToBytes_Aes(plainText, keyBytes, ivBytes);

            // Return Base64-encoded encrypted text
            return Convert.ToBase64String(encryptedText);
        }

        /// <summary>
        /// Decrypts the given encrypted text using AES decryption.
        /// </summary>
        /// <param name="encryptedText">Base64-encoded encrypted text.</param>
        /// <returns>The decrypted plaintext.</returns>
        public static string textDecryption(string encryptedText)
        {
            if (Key == null || IV == null)
            {
                throw new InvalidOperationException("Key and IV must be initialized.");
            }

            // Convert Base64-encoded Key and IV back to byte arrays
            byte[] keyBytes = Convert.FromBase64String(Key);
            byte[] ivBytes = Convert.FromBase64String(IV);

            // Convert Base64-encoded encrypted text to byte array
            byte[] encryptedBytes = Convert.FromBase64String(encryptedText);

            // Decrypt the encrypted text
            string decryptedText = DecryptStringFromBytes_Aes(encryptedBytes, keyBytes, ivBytes);

            return decryptedText;
        }

        /// <summary>
        /// Encrypts a string using AES encryption.
        /// </summary>
        /// <param name="plainText">The plaintext to encrypt.</param>
        /// <param name="Key">The AES encryption key (byte array).</param>
        /// <param name="IV">The AES initialization vector (byte array).</param>
        /// <returns>Encrypted byte array.</returns>
        static byte[] EncryptStringToBytes_Aes(string plainText, byte[] Key, byte[] IV)
        {
            if (plainText == null || plainText.Length <= 0)
                throw new ArgumentNullException(nameof(plainText));
            if (Key == null || Key.Length <= 0)
                throw new ArgumentNullException(nameof(Key));
            if (IV == null || IV.Length <= 0)
                throw new ArgumentNullException(nameof(IV));

            byte[] encrypted;

            // Create an AES object
            using (Aes aesAlg = Aes.Create())
            {
                aesAlg.Key = Key; // Set the key
                aesAlg.IV = IV;   // Set the initialization vector

                ICryptoTransform encryptor = aesAlg.CreateEncryptor(aesAlg.Key, aesAlg.IV);
                using (MemoryStream msEncrypt = new MemoryStream())
                {
                    using (CryptoStream csEncrypt = new CryptoStream(msEncrypt, encryptor, CryptoStreamMode.Write))
                    {
                        using (StreamWriter swEncrypt = new StreamWriter(csEncrypt))
                        {
                            swEncrypt.Write(plainText);
                        }
                        encrypted = msEncrypt.ToArray();
                    }
                }
            }

            return encrypted;
        }

        /// <summary>
        /// Decrypts a byte array using AES decryption.
        /// </summary>
        /// <param name="cipherText">The encrypted byte array.</param>
        /// <param name="Key">The AES decryption key (byte array).</param>
        /// <param name="IV">The AES initialization vector (byte array).</param>
        /// <returns>Decrypted plaintext string.</returns>
        static string DecryptStringFromBytes_Aes(byte[] cipherText, byte[] Key, byte[] IV)
        {
            if (cipherText == null || cipherText.Length <= 0)
                throw new ArgumentNullException(nameof(cipherText));
            if (Key == null || Key.Length <= 0)
                throw new ArgumentNullException(nameof(Key));
            if (IV == null || IV.Length <= 0)
                throw new ArgumentNullException(nameof(IV));

            string plaintext = null;

            using (Aes aesAlg = Aes.Create())
            {
                aesAlg.Key = Key; // Set the key
                aesAlg.IV = IV;   // Set the initialization vector

                ICryptoTransform decryptor = aesAlg.CreateDecryptor(aesAlg.Key, aesAlg.IV);
                using (MemoryStream msDecrypt = new MemoryStream(cipherText))
                {
                    using (CryptoStream csDecrypt = new CryptoStream(msDecrypt, decryptor, CryptoStreamMode.Read))
                    {
                        using (StreamReader srDecrypt = new StreamReader(csDecrypt))
                        {
                            plaintext = srDecrypt.ReadToEnd();
                        }
                    }
                }
            }

            return plaintext;
        }
    }
}


/* 
Reference for RNG in C#: https://blogs.siliconorchid.com/post/coding-inspiration/randomness-in-dotnet/
*/