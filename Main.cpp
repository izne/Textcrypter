//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop

#include "CryptoHelper.h"

#include "Main.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TMainForm *MainForm;

static const UnicodeString SECRET_KEY = "0123456789ABCDEF0123456789ABCDEF";
static const AnsiString INIT_VEC   = "ABCDEF0123456789";

static UnicodeString GetSelectedCipherName(TComboBox *combo)
{
    if (!combo) {
        return L"AES-256-CBC";
    }
    if (combo->ItemIndex >= 0 && combo->ItemIndex < combo->Items->Count) {
        return combo->Items->Strings[combo->ItemIndex];
    }
    UnicodeString typed = combo->Text.Trim();
    return typed.IsEmpty() ? UnicodeString(L"AES-256-CBC") : typed;
}

static UnicodeString QueryVersionString(const void *verBlock,
                                        WORD langId,
                                        WORD codePage,
                                        const wchar_t *fieldName)
{
    wchar_t subBlock[128];
    wsprintfW(subBlock, L"\\StringFileInfo\\%04x%04x\\%s", langId, codePage, fieldName);

    LPVOID valuePtr = NULL;
    UINT valueLen = 0;
    if (VerQueryValueW(const_cast<void*>(verBlock), subBlock, &valuePtr, &valueLen) &&
        valuePtr != NULL && valueLen > 0)
    {
        return UnicodeString(static_cast<const wchar_t*>(valuePtr));
    }
    return L"";
}

static UnicodeString GetFileDetailsText(const UnicodeString& filePath)
{
    DWORD handle = 0;
    DWORD size = GetFileVersionInfoSizeW(filePath.c_str(), &handle);
    if (size == 0) {
        return L"File: " + filePath + L"\r\n(No version resource info available.)";
    }

    TBytes buffer;
    buffer.Length = size;
    if (!GetFileVersionInfoW(filePath.c_str(), handle, size, &buffer[0])) {
        return L"File: " + filePath + L"\r\n(Failed to read version info.)";
    }

    struct LANGANDCODEPAGE {
        WORD wLanguage;
        WORD wCodePage;
    } *lpTranslate = NULL;
    UINT cbTranslate = 0;

    WORD lang = 0x0409;     // Fallback: US English
    WORD codePage = 0x04B0; // Fallback: Unicode

    if (VerQueryValueW(&buffer[0], L"\\VarFileInfo\\Translation",
                       reinterpret_cast<LPVOID*>(&lpTranslate), &cbTranslate) &&
        lpTranslate != NULL && cbTranslate >= sizeof(LANGANDCODEPAGE))
    {
        lang = lpTranslate[0].wLanguage;
        codePage = lpTranslate[0].wCodePage;
    }

    UnicodeString desc    = QueryVersionString(&buffer[0], lang, codePage, L"FileDescription");
    UnicodeString version = QueryVersionString(&buffer[0], lang, codePage, L"FileVersion");
    UnicodeString product = QueryVersionString(&buffer[0], lang, codePage, L"ProductName");
    UnicodeString company = QueryVersionString(&buffer[0], lang, codePage, L"CompanyName");

    UnicodeString out = L"File: " + filePath;
    if (!desc.IsEmpty())    out += L"\r\nDescription: " + desc;
    if (!version.IsEmpty()) out += L"\r\nVersion: " + version;
    if (!product.IsEmpty()) out += L"\r\nProduct: " + product;
    if (!company.IsEmpty()) out += L"\r\nCompany: " + company;
    return out;
}

void __fastcall TMainForm::SyncLoadedDllLabel()
{
    UnicodeString loadedDll = OpenSSLCrypto::GetLoadedDllName();
    if (loadedDll.IsEmpty()) {
        lblCryptoLib->Caption = UnicodeString(L"(none)");
    } else {
        lblCryptoLib->Caption = loadedDll + ":";
    }
}

void __fastcall TMainForm::UpdateKeyLengthHint()
{
    UnicodeString cipherName = GetSelectedCipherName(inputSelectedCipher);
    int keyBytes = OpenSSLCrypto::GetKeyLength(cipherName);
    if (keyBytes > 0) {
        lblRequiredKeyLen->Caption = IntToStr(keyBytes) + L" bytes (" + IntToStr(keyBytes * 8) + L" bits)";
    } else {
        lblRequiredKeyLen->Caption = L"?";
    }
}

//---------------------------------------------------------------------------
__fastcall TMainForm::TMainForm(TComponent* Owner)
	: TForm(Owner)
{
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::btnDecryptClick(TObject *Sender)
{
    try {
        UnicodeString cipherName = GetSelectedCipherName(inputSelectedCipher);
        bool useBase64 = chkBase64->Checked;
        // Right memo -> Decrypt -> Left memo
        MemoPlain->Text = OpenSSLCrypto::DecryptText(MemoEncrypted->Text,
                                                     inputSecretKey->Text,
                                                     INIT_VEC,
                                                     cipherName,
                                                     useBase64);
        SyncLoadedDllLabel();
    }
    catch (const Exception &e) {
        ShowMessage("Decryption error: " + e.Message);
    }
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::btnEncryptClick(TObject *Sender)
{
    try {
        UnicodeString cipherName = GetSelectedCipherName(inputSelectedCipher);
        bool useBase64 = chkBase64->Checked;
        // Left memo -> Encrypt -> Right memo
        MemoEncrypted->Text = OpenSSLCrypto::EncryptText(MemoPlain->Text,
                                                         inputSecretKey->Text,
                                                         INIT_VEC,
                                                         cipherName,
                                                         useBase64);
        SyncLoadedDllLabel();
    }
    catch (const Exception &e) {
        ShowMessage("Encryption error: " + e.Message);
    }
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::btnClearClick(TObject *Sender)
{
	MemoPlain->Clear();
	MemoEncrypted->Clear();
	lblLenPlain->Caption = MemoPlain->GetTextLen();
	lblLenEnco->Caption = MemoEncrypted->GetTextLen();
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::FormCreate(TObject *Sender)
{
	inputSecretKey->Text = SECRET_KEY;
	inputSecretKey->Color = clBtnFace;

	try {
		OpenSSLCrypto::PopulateCiphers(inputSelectedCipher->Items);
		int idx = inputSelectedCipher->Items->IndexOf(L"AES-256-CBC");
        if (idx >= 0) {
			inputSelectedCipher->ItemIndex = idx;
		} else if (inputSelectedCipher->Items->Count > 0) {
			inputSelectedCipher->ItemIndex = 0;
        }
    }
    catch (const Exception &e) {
        ShowMessage("Failed to load ciphers: " + e.Message);
	}

    SyncLoadedDllLabel();
	UpdateKeyLengthHint();
    lblRemaining->Caption = IntToStr(inputSecretKey->Text.Length()) + " of";
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::inputSecretKeyChange(TObject *Sender)
{
    inputSecretKey->Color = clWhite;
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::inputSecretKeyKeyUp(TObject *Sender, WORD &Key, TShiftState Shift)
{
    lblRemaining->Caption = IntToStr(inputSecretKey->Text.Length()) + " of";
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::btnAboutClick(TObject *Sender)
{
    UnicodeString dllName = OpenSSLCrypto::GetLoadedDllName();
    if (dllName.IsEmpty()) {
        dllName = L"libcrypto-4.dll";
    }

    UnicodeString dllPath = ExtractFilePath(Application->ExeName) + dllName;
    if (!FileExists(dllPath)) {
        dllPath = dllName;
    }

    SyncLoadedDllLabel();

    UnicodeString info = GetFileDetailsText(Application->ExeName) +
                         L"\r\n\r\n" +
                         GetFileDetailsText(dllPath);
    ShowMessage(info);
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::inputSelectedCipherChange(TObject *Sender)
{
    UpdateKeyLengthHint();
}
//---------------------------------------------------------------------------


void __fastcall TMainForm::MemoPlainKeyUp(TObject *Sender, WORD &Key, TShiftState Shift)

{
    lblLenPlain->Caption = MemoPlain->GetTextLen();
}
//---------------------------------------------------------------------------


void __fastcall TMainForm::MemoEncryptedKeyUp(TObject *Sender, WORD &Key, TShiftState Shift)

{
    lblLenEnco->Caption = MemoEncrypted->GetTextLen();
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::MemoPlainChange(TObject *Sender)
{
    lblLenPlain->Caption = MemoPlain->GetTextLen();
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::MemoEncryptedChange(TObject *Sender)
{
    lblLenEnco->Caption = MemoEncrypted->GetTextLen();
}
//---------------------------------------------------------------------------

