// CryptoHelper.cpp
#include <vcl.h>
#pragma hdrstop

#include "CryptoHelper.h"
#include <windows.h>
#include <System.Classes.hpp>
#include <System.NetEncoding.hpp>
#include <vector>

// Opaque OpenSSL structs
struct EVP_CIPHER_CTX;
struct EVP_CIPHER;

// Function pointer typedefs matching OpenSSL's C API
typedef EVP_CIPHER_CTX* (__cdecl *t_EVP_CIPHER_CTX_new)(void);
typedef void (__cdecl *t_EVP_CIPHER_CTX_free)(EVP_CIPHER_CTX *c);
typedef int (__cdecl *t_EVP_EncryptInit_ex)(EVP_CIPHER_CTX *ctx, const EVP_CIPHER *cipher, void *impl, const unsigned char *key, const unsigned char *iv);
typedef int (__cdecl *t_EVP_EncryptUpdate)(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl, const unsigned char *in, int inl);
typedef int (__cdecl *t_EVP_EncryptFinal_ex)(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl);
typedef int (__cdecl *t_EVP_DecryptInit_ex)(EVP_CIPHER_CTX *ctx, const EVP_CIPHER *cipher, void *impl, const unsigned char *key, const unsigned char *iv);
typedef int (__cdecl *t_EVP_DecryptUpdate)(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl, const unsigned char *in, int inl);
typedef int (__cdecl *t_EVP_DecryptFinal_ex)(EVP_CIPHER_CTX *ctx, unsigned char *outm, int *outl);

typedef void (__cdecl *t_CipherDoAllFn)(const EVP_CIPHER *cipher,
                                       const char *from,
                                       const char *to,
                                       void *arg);
typedef void (__cdecl *t_EVP_CIPHER_do_all_sorted)(t_CipherDoAllFn fn, void *arg);
typedef const EVP_CIPHER* (__cdecl *t_EVP_get_cipherbyname)(const char *name);
typedef int (__cdecl *t_EVP_CIPHER_get_key_length)(const EVP_CIPHER *cipher);

namespace {

struct CryptoSession {
    HMODULE hCrypto;
    UnicodeString loadedFileName;
    bool funcsResolved;

    t_EVP_CIPHER_CTX_new        fn_CTX_new;
    t_EVP_CIPHER_CTX_free       fn_CTX_free;
    t_EVP_EncryptInit_ex        fn_EncryptInit;
    t_EVP_EncryptUpdate         fn_EncryptUpd;
    t_EVP_EncryptFinal_ex       fn_EncryptFinal;
    t_EVP_DecryptInit_ex        fn_DecryptInit;
    t_EVP_DecryptUpdate         fn_DecryptUpd;
    t_EVP_DecryptFinal_ex       fn_DecryptFinal;
    t_EVP_CIPHER_do_all_sorted  fn_do_all_sorted;
    t_EVP_get_cipherbyname      fn_get_cipherbyname;
    t_EVP_CIPHER_get_key_length fn_get_key_len;

    CryptoSession()
        : hCrypto(NULL),
          loadedFileName(L""),
          funcsResolved(false),
          fn_CTX_new(NULL),
          fn_CTX_free(NULL),
          fn_EncryptInit(NULL),
          fn_EncryptUpd(NULL),
          fn_EncryptFinal(NULL),
          fn_DecryptInit(NULL),
          fn_DecryptUpd(NULL),
          fn_DecryptFinal(NULL),
          fn_do_all_sorted(NULL),
          fn_get_cipherbyname(NULL),
          fn_get_key_len(NULL)
    {
    }

    void ResetPointers()
    {
        funcsResolved = false;
        fn_CTX_new = NULL;
        fn_CTX_free = NULL;
        fn_EncryptInit = NULL;
        fn_EncryptUpd = NULL;
        fn_EncryptFinal = NULL;
        fn_DecryptInit = NULL;
        fn_DecryptUpd = NULL;
        fn_DecryptFinal = NULL;
        fn_do_all_sorted = NULL;
        fn_get_cipherbyname = NULL;
        fn_get_key_len = NULL;
    }

    bool ResolveFunctions()
    {
        if (!hCrypto) {
            return false;
        }
        if (funcsResolved) {
            return true;
        }

        fn_CTX_new          = (t_EVP_CIPHER_CTX_new)GetProcAddress(hCrypto, "EVP_CIPHER_CTX_new");
        fn_CTX_free         = (t_EVP_CIPHER_CTX_free)GetProcAddress(hCrypto, "EVP_CIPHER_CTX_free");
        fn_EncryptInit      = (t_EVP_EncryptInit_ex)GetProcAddress(hCrypto, "EVP_EncryptInit_ex");
        fn_EncryptUpd       = (t_EVP_EncryptUpdate)GetProcAddress(hCrypto, "EVP_EncryptUpdate");
        fn_EncryptFinal     = (t_EVP_EncryptFinal_ex)GetProcAddress(hCrypto, "EVP_EncryptFinal_ex");
        fn_DecryptInit      = (t_EVP_DecryptInit_ex)GetProcAddress(hCrypto, "EVP_DecryptInit_ex");
        fn_DecryptUpd       = (t_EVP_DecryptUpdate)GetProcAddress(hCrypto, "EVP_DecryptUpdate");
        fn_DecryptFinal     = (t_EVP_DecryptFinal_ex)GetProcAddress(hCrypto, "EVP_DecryptFinal_ex");
        fn_do_all_sorted    = (t_EVP_CIPHER_do_all_sorted)GetProcAddress(hCrypto, "EVP_CIPHER_do_all_sorted");
        fn_get_cipherbyname = (t_EVP_get_cipherbyname)GetProcAddress(hCrypto, "EVP_get_cipherbyname");
        fn_get_key_len      = (t_EVP_CIPHER_get_key_length)GetProcAddress(hCrypto, "EVP_CIPHER_get_key_length");

        if (!fn_get_key_len) {
            fn_get_key_len = (t_EVP_CIPHER_get_key_length)GetProcAddress(hCrypto, "EVP_CIPHER_key_length");
        }

        funcsResolved = (fn_CTX_new && fn_CTX_free &&
                         fn_EncryptInit && fn_EncryptUpd && fn_EncryptFinal &&
                         fn_DecryptInit && fn_DecryptUpd && fn_DecryptFinal &&
                         fn_do_all_sorted && fn_get_cipherbyname && fn_get_key_len);
        return funcsResolved;
    }
};

CryptoSession& GetCryptoSession()
{
    static CryptoSession session;
    return session;
}

UnicodeString ResolveActualModuleFileName(HMODULE hMod, const wchar_t *fallbackName)
{
    if (hMod) {
        wchar_t pathBuf[MAX_PATH * 2] = {0};
        if (GetModuleFileNameW(hMod, pathBuf, MAX_PATH * 2) > 0) {
            UnicodeString name = ExtractFileName(UnicodeString(pathBuf));
            if (!name.IsEmpty()) {
                return name;
            }
        }
    }
    return fallbackName ? UnicodeString(fallbackName) : UnicodeString(L"");
}

std::vector<unsigned char> DecodeHexToBytes(const UnicodeString& hexText)
{
    AnsiString cleanHex = AnsiString(hexText).Trim();
    cleanHex = StringReplace(cleanHex, "\r", "", TReplaceFlags() << rfReplaceAll);
    cleanHex = StringReplace(cleanHex, "\n", "", TReplaceFlags() << rfReplaceAll);

    if (cleanHex.Length() == 0 || (cleanHex.Length() % 2) != 0) {
        throw Exception("Invalid encrypted hex string length.");
    }

    int byteLen = cleanHex.Length() / 2;
    std::vector<unsigned char> cipherBytes(byteLen);
    HexToBin(cleanHex.c_str(), (char*)&cipherBytes[0], byteLen);
    return cipherBytes;
}

std::vector<unsigned char> DecodeBase64ToBytes(const UnicodeString& b64Text)
{
    UnicodeString cleanB64 = b64Text.Trim();
    cleanB64 = StringReplace(cleanB64, L"\r", L"", TReplaceFlags() << rfReplaceAll);
    cleanB64 = StringReplace(cleanB64, L"\n", L"", TReplaceFlags() << rfReplaceAll);

    if (cleanB64.IsEmpty()) {
        throw Exception("Encrypted Base64 string is empty.");
    }

    TBytes decoded = TNetEncoding::Base64->DecodeStringToBytes(cleanB64);
    if (decoded.Length <= 0) {
        throw Exception("Invalid Base64 ciphertext.");
    }

    std::vector<unsigned char> cipherBytes(decoded.Length);
    for (int i = 0; i < decoded.Length; ++i) {
        cipherBytes[i] = decoded[i];
    }
    return cipherBytes;
}

UnicodeString EncodeBytesOutput(const std::vector<unsigned char>& buf, int totalLen, bool useBase64)
{
    if (totalLen <= 0) {
        return L"";
    }

    if (useBase64) {
        TBytes raw;
        raw.Length = totalLen;
        for (int i = 0; i < totalLen; ++i) {
            raw[i] = static_cast<Byte>(buf[i]);
        }
        return TNetEncoding::Base64->EncodeBytesToString(&raw[0], totalLen);
    }

    std::vector<char> srcCopy(totalLen);
    for (int i = 0; i < totalLen; ++i) {
        srcCopy[i] = static_cast<char>(buf[i]);
    }

    std::vector<char> hexBuf(totalLen * 2 + 1, 0);
    BinToHex(&srcCopy[0], &hexBuf[0], totalLen);
    return UnicodeString(AnsiString(&hexBuf[0], totalLen * 2));
}

} // namespace

void OpenSSLCrypto::UnloadCryptoDLL()
{
    CryptoSession& s = GetCryptoSession();
    if (s.hCrypto) {
        FreeLibrary(s.hCrypto);
        s.hCrypto = NULL;
    }
    s.loadedFileName = L"";
    s.ResetPointers();
}

bool OpenSSLCrypto::EnsureLoaded(UnicodeString *outLoadedFileName)
{
    CryptoSession& s = GetCryptoSession();

    if (!s.hCrypto) {
        const wchar_t *dllNames[] = {
            L"libcrypto-4.dll",
            L"libcrypto-3.dll",
            L"libcrypto-1_1.dll",
            L"libcrypto.dll"
        };
        const int count = sizeof(dllNames) / sizeof(dllNames[0]);
        UnicodeString exeDir = ExtractFilePath(Application->ExeName);

        for (int i = 0; i < count; ++i) {
            UnicodeString candidate = dllNames[i];
            UnicodeString localPath = exeDir + candidate;
            HMODULE hMod = LoadLibraryW(FileExists(localPath) ? localPath.c_str() : candidate.c_str());
            if (hMod) {
                s.hCrypto = hMod;
                s.loadedFileName = ResolveActualModuleFileName(hMod, dllNames[i]);
                s.ResetPointers();
                break;
            }
        }
    }

    if (!s.hCrypto) {
        if (outLoadedFileName) {
            *outLoadedFileName = L"";
        }
        return false;
    }

    if (!s.ResolveFunctions()) {
        UnloadCryptoDLL();
        if (outLoadedFileName) {
            *outLoadedFileName = L"";
        }
        return false;
    }

    if (outLoadedFileName) {
        *outLoadedFileName = s.loadedFileName;
    }
    return true;
}

bool OpenSSLCrypto::ReloadCryptoDLL(UnicodeString *outLoadedFileName)
{
    UnloadCryptoDLL();
    return EnsureLoaded(outLoadedFileName);
}

UnicodeString OpenSSLCrypto::GetLoadedDllName()
{
    CryptoSession& s = GetCryptoSession();
    if (!s.hCrypto) {
        EnsureLoaded(NULL);
    }
    return s.loadedFileName;
}

static CryptoSession& RequireReadySession()
{
    if (!OpenSSLCrypto::EnsureLoaded(NULL)) {
        throw Exception("Could not load libcrypto DLL or resolve required EVP functions.");
    }
    return GetCryptoSession();
}

static void __cdecl CollectCipherCallback(const EVP_CIPHER *cipher,
                                        const char *from,
                                        const char *to,
                                        void *arg)
{
    (void)to;
    TStrings *items = static_cast<TStrings*>(arg);
    if (!items || !cipher || !from || !*from) {
        return;
    }

    UnicodeString name = UnicodeString(AnsiString(from));
    if (items->IndexOf(name) == -1) {
        items->Add(name);
    }
}

void OpenSSLCrypto::PopulateCiphers(TStrings *items)
{
    if (!items) return;

    CryptoSession& s = RequireReadySession();

    items->BeginUpdate();
    try {
        items->Clear();
        s.fn_do_all_sorted(&CollectCipherCallback, items);
    }
    __finally {
        items->EndUpdate();
    }
}

int OpenSSLCrypto::GetKeyLength(const UnicodeString& cipherName)
{
    if (cipherName.IsEmpty()) {
        return 0;
    }

    CryptoSession& s = RequireReadySession();
    AnsiString ansiCipher = AnsiString(cipherName);

    const EVP_CIPHER *cipher = s.fn_get_cipherbyname(ansiCipher.c_str());
    if (!cipher) {
        return 0;
    }

    return s.fn_get_key_len(cipher);
}

UnicodeString OpenSSLCrypto::EncryptText(const UnicodeString& plainText,
                                       const AnsiString& key32Bytes,
                                       const AnsiString& iv16Bytes,
                                       const UnicodeString& cipherName,
                                       bool useBase64)
{
    if (key32Bytes.IsEmpty() || iv16Bytes.IsEmpty()) {
        throw Exception("Key and IV must not be empty.");
    }

    CryptoSession& s = RequireReadySession();
    AnsiString ansiCipher = AnsiString(cipherName.IsEmpty() ? UnicodeString(L"AES-256-CBC") : cipherName);

    const EVP_CIPHER *cipher = s.fn_get_cipherbyname(ansiCipher.c_str());
    if (!cipher) {
        throw Exception("Unknown or unsupported cipher: " + UnicodeString(ansiCipher));
    }

    UTF8String utf8Data = UTF8String(plainText);
    int inputLen = utf8Data.Length();

    // Extra block space covers block padding (or stream/AEAD overhead)
    std::vector<unsigned char> cipherBuf(inputLen + 32);
    int len = 0, totalLen = 0;

    EVP_CIPHER_CTX *ctx = s.fn_CTX_new();
    if (!ctx) {
        throw Exception("Failed to create EVP_CIPHER_CTX.");
    }

    try {
        if (1 != s.fn_EncryptInit(ctx, cipher, NULL,
                                  (const unsigned char*)key32Bytes.c_str(),
                                  (const unsigned char*)iv16Bytes.c_str())) {
            throw Exception("EVP_EncryptInit_ex failed (check key/IV length for " + UnicodeString(ansiCipher) + ").");
        }

        if (1 != s.fn_EncryptUpd(ctx, &cipherBuf[0], &len,
                                 (const unsigned char*)utf8Data.c_str(), inputLen)) {
            throw Exception("EVP_EncryptUpdate failed.");
        }
        totalLen = len;

        if (1 != s.fn_EncryptFinal(ctx, &cipherBuf[0] + totalLen, &len)) {
            throw Exception("EVP_EncryptFinal_ex failed.");
        }
        totalLen += len;
    }
    __finally {
        s.fn_CTX_free(ctx);
    }

	return EncodeBytesOutput(cipherBuf, totalLen, useBase64);
}

UnicodeString OpenSSLCrypto::DecryptText(const UnicodeString& cipherText,
                                       const AnsiString& key32Bytes,
                                       const AnsiString& iv16Bytes,
                                       const UnicodeString& cipherName,
                                       bool useBase64)
{
    if (key32Bytes.IsEmpty() || iv16Bytes.IsEmpty()) {
        throw Exception("Key and IV must not be empty.");
    }

    // Decode first (Base64 -> raw bytes, or Hex -> raw bytes), then decrypt
    std::vector<unsigned char> cipherBytes = useBase64
        ? DecodeBase64ToBytes(cipherText)
        : DecodeHexToBytes(cipherText);

    CryptoSession& s = RequireReadySession();
    AnsiString ansiCipher = AnsiString(cipherName.IsEmpty() ? UnicodeString(L"AES-256-CBC") : cipherName);

    const EVP_CIPHER *cipher = s.fn_get_cipherbyname(ansiCipher.c_str());
    if (!cipher) {
        throw Exception("Unknown or unsupported cipher: " + UnicodeString(ansiCipher));
    }

    std::vector<unsigned char> plainBuf(cipherBytes.size() + 32);
    int len = 0, totalLen = 0;

    EVP_CIPHER_CTX *ctx = s.fn_CTX_new();
    if (!ctx) {
        throw Exception("Failed to create EVP_CIPHER_CTX.");
    }

    try {
        if (1 != s.fn_DecryptInit(ctx, cipher, NULL,
                                  (const unsigned char*)key32Bytes.c_str(),
                                  (const unsigned char*)iv16Bytes.c_str())) {
            throw Exception("EVP_DecryptInit_ex failed (check key/IV length for " + UnicodeString(ansiCipher) + ").");
        }

        if (1 != s.fn_DecryptUpd(ctx, &plainBuf[0], &len, &cipherBytes[0], (int)cipherBytes.size())) {
            throw Exception("EVP_DecryptUpdate failed.");
        }
        totalLen = len;

        if (1 != s.fn_DecryptFinal(ctx, &plainBuf[0] + totalLen, &len)) {
            throw Exception("EVP_DecryptFinal_ex failed (wrong key/IV, cipher, or corrupted data).");
        }
        totalLen += len;
    }
    __finally {
        s.fn_CTX_free(ctx);
    }

    UTF8String result((const char*)&plainBuf[0], totalLen);
    return UnicodeString(result);
}
