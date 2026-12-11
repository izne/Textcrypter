//---------------------------------------------------------------------------

#ifndef MainH
#define MainH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
//---------------------------------------------------------------------------
class TMainForm : public TForm
{
__published:	// IDE-managed Components
	TMemo *MemoPlain;
	TButton *btnDecrypt;
	TButton *btnEncrypt;
	TMemo *MemoEncrypted;
	TButton *btnClear;
	TComboBox *inputSelectedCipher;
	TButton *btnAbout;
	TEdit *inputSecretKey;
	TLabel *lblKey;
	TLabel *lblCryptoLib;
	TLabel *lblRemaining;
	TLabel *lblRequiredKeyLen;
	TCheckBox *chkBase64;
	TLabel *lblLenPlain;
	TLabel *lblLenEnco;
	void __fastcall btnDecryptClick(TObject *Sender);
	void __fastcall btnEncryptClick(TObject *Sender);
	void __fastcall btnClearClick(TObject *Sender);
	void __fastcall FormCreate(TObject *Sender);
	void __fastcall inputSecretKeyChange(TObject *Sender);
	void __fastcall inputSecretKeyKeyUp(TObject *Sender, WORD &Key, TShiftState Shift);
	void __fastcall btnAboutClick(TObject *Sender);
	void __fastcall inputSelectedCipherChange(TObject *Sender);
	void __fastcall MemoPlainKeyUp(TObject *Sender, WORD &Key, TShiftState Shift);
	void __fastcall MemoEncryptedKeyUp(TObject *Sender, WORD &Key, TShiftState Shift);
	void __fastcall MemoPlainChange(TObject *Sender);
	void __fastcall MemoEncryptedChange(TObject *Sender);




private:	// User declarations
public:		// User declarations
	__fastcall TMainForm(TComponent* Owner);
	void __fastcall TMainForm::UpdateKeyLengthHint();
    void __fastcall SyncLoadedDllLabel();
};
//---------------------------------------------------------------------------
extern PACKAGE TMainForm *MainForm;
//---------------------------------------------------------------------------
#endif
