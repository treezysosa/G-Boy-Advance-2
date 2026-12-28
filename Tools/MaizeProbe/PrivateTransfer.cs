// Standard-library envelope encryption for temporary private CI fixtures.
// The ephemeral private key exists only on the disposable Windows runner.
using System;
using System.IO;
using System.Text.Json;
using System.Security.Cryptography;
public static class MaizePrivateTransfer {
    public static void Create(string privatePath,string publicPath,string run) {
        using(var rsa=RSA.Create(3072)) {
            File.WriteAllBytes(privatePath,rsa.ExportPkcs8PrivateKey());
            File.WriteAllText(publicPath,JsonSerializer.Serialize(new {format="gba2.private-ci-key",run=run,publicKey=Convert.ToBase64String(rsa.ExportSubjectPublicKeyInfo())}));
        }
    }
    public static void SealImage(string publicKey,string inputPath,string outputPath) {
        var key=RandomNumberGenerator.GetBytes(32);var nonce=RandomNumberGenerator.GetBytes(12);var plain=File.ReadAllBytes(inputPath);var cipher=new byte[plain.Length];var tag=new byte[16];
        try {using(var aes=new AesGcm(key,16)){aes.Encrypt(nonce,plain,cipher,tag);}using(var rsa=RSA.Create()){int n;rsa.ImportSubjectPublicKeyInfo(Convert.FromBase64String(publicKey),out n);var wrapped=rsa.Encrypt(key,RSAEncryptionPadding.OaepSHA256);File.WriteAllText(outputPath,JsonSerializer.Serialize(new {format="gba2.private-ci-image",wrappedKey=Convert.ToBase64String(wrapped),nonce=Convert.ToBase64String(nonce),tag=Convert.ToBase64String(tag),cipher=Convert.ToBase64String(cipher)}));}}
        finally {CryptographicOperations.ZeroMemory(key);CryptographicOperations.ZeroMemory(plain);}
    }
    public static void Open(string privatePath,string manifestPath,string payloadPath,string zipPath) {
        using(var json=JsonDocument.Parse(File.ReadAllText(manifestPath))) {
            var root=json.RootElement;
            if(root.GetProperty("format").GetString()!="gba2.private-ci-fixture")throw new Exception("Invalid fixture envelope");
            byte[] cipher=File.ReadAllBytes(payloadPath),key;
            if(cipher.Length>64*1024*1024)throw new Exception("Oversized fixture");
            if(Convert.ToHexString(SHA256.HashData(cipher)).ToLowerInvariant()!=root.GetProperty("cipherSha256").GetString())throw new Exception("Fixture transfer checksum mismatch");
            using(var rsa=RSA.Create()) {
                var secret=File.ReadAllBytes(privatePath);
                try {int n;rsa.ImportPkcs8PrivateKey(secret,out n);key=rsa.Decrypt(Convert.FromBase64String(root.GetProperty("wrappedKey").GetString()),RSAEncryptionPadding.OaepSHA256);}
                finally {CryptographicOperations.ZeroMemory(secret);}
            }
            try {
                var nonce=Convert.FromBase64String(root.GetProperty("nonce").GetString());
                var tag=Convert.FromBase64String(root.GetProperty("tag").GetString());
                if(key.Length!=32||nonce.Length!=12||tag.Length!=16)throw new Exception("Invalid fixture envelope sizes");
                var plain=new byte[cipher.Length];
                try {using(var aes=new AesGcm(key,16)){aes.Decrypt(nonce,cipher,tag,plain);}File.WriteAllBytes(zipPath,plain);}
                finally {CryptographicOperations.ZeroMemory(plain);}
            } finally {CryptographicOperations.ZeroMemory(key);}
        }
    }
}
