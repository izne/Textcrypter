// CryptoHelper.h
#ifndef CryptoHelperH
#define CryptoHelperH

#include <System.Classes.hpp>
#include <System.SysUtils.hpp>

class OpenSSLCrypto {
public:
    static bool EnsureLoaded(UnicodeString *outLoadedFileName = NULL);
    static void UnloadCryptoDLL();
    static bool ReloadCryptoDLL(UnicodeString *outLoadedFileName = NULL);
    static UnicodeString GetLoadedDllName();

    static void PopulateCiphers(TStrings *items);
    static int GetKeyLength(const UnicodeString& cipherName);

    static UnicodeString EncryptText(const UnicodeString& plainText,
                                     const AnsiString& key32Bytes,
                                     const AnsiString& iv16Bytes,
                                     const UnicodeString& cipherName,
                                     bool useBase64 = false);

    static UnicodeString DecryptText(const UnicodeString& cipherText,
                                     const AnsiString& key32Bytes,
                                     const AnsiString& iv16Bytes,
                                     const UnicodeString& cipherName,
                                     bool useBase64 = false);
};

#endif
