object MainForm: TMainForm
  Left = 0
  Top = 0
  BorderStyle = bsDialog
  Caption = 'Textcrypt v0.5'
  ClientHeight = 656
  ClientWidth = 1032
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  OldCreateOrder = False
  Position = poScreenCenter
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 13
  object lblKey: TLabel
    Left = 175
    Top = 8
    Width = 22
    Height = 13
    Caption = 'Key:'
  end
  object lblCryptoLib: TLabel
    Left = 8
    Top = 8
    Width = 21
    Height = 13
    Caption = 'DLL:'
  end
  object lblRemaining: TLabel
    Left = 343
    Top = 45
    Width = 18
    Height = 13
    Caption = 'rem'
  end
  object lblRequiredKeyLen: TLabel
    Left = 369
    Top = 45
    Width = 75
    Height = 13
    Caption = 'requiredKeyLen'
  end
  object lblLenPlain: TLabel
    Left = 466
    Top = 639
    Width = 6
    Height = 13
    Alignment = taRightJustify
    Caption = '0'
  end
  object lblLenEnco: TLabel
    Left = 1017
    Top = 639
    Width = 6
    Height = 13
    Alignment = taRightJustify
    Caption = '0'
  end
  object MemoPlain: TMemo
    Left = 8
    Top = 64
    Width = 464
    Height = 569
    Ctl3D = False
    ParentCtl3D = False
    ScrollBars = ssVertical
    TabOrder = 0
    OnKeyUp = MemoPlainKeyUp
  end
  object btnDecrypt: TButton
    Left = 478
    Top = 321
    Width = 75
    Height = 25
    Caption = #8592' Decrypt'
    TabOrder = 1
    OnClick = btnDecryptClick
  end
  object btnEncrypt: TButton
    Left = 478
    Top = 290
    Width = 75
    Height = 25
    Caption = 'Encrypt '#8594
    DoubleBuffered = False
    ParentDoubleBuffered = False
    TabOrder = 2
    OnClick = btnEncryptClick
  end
  object MemoEncrypted: TMemo
    Left = 559
    Top = 64
    Width = 464
    Height = 569
    Color = clMenu
    Ctl3D = False
    ParentCtl3D = False
    ScrollBars = ssVertical
    TabOrder = 3
    OnKeyUp = MemoEncryptedKeyUp
  end
  object btnClear: TButton
    Left = 478
    Top = 352
    Width = 75
    Height = 25
    Caption = '< Clear >'
    TabOrder = 4
    OnClick = btnClearClick
  end
  object inputSelectedCipher: TComboBox
    Left = 8
    Top = 23
    Width = 161
    Height = 21
    BevelKind = bkFlat
    Ctl3D = False
    ParentCtl3D = False
    TabOrder = 5
    Text = 'AES-256-CBC'
    OnChange = inputSelectedCipherChange
    Items.Strings = (
      'AES-256-CBC')
  end
  object btnAbout: TButton
    Left = 478
    Top = 383
    Width = 75
    Height = 25
    Caption = 'About'
    TabOrder = 6
    OnClick = btnAboutClick
  end
  object inputSecretKey: TEdit
    Left = 175
    Top = 24
    Width = 282
    Height = 19
    Ctl3D = False
    ParentCtl3D = False
    TabOrder = 7
    Text = 'inputSecretKey'
    OnChange = inputSecretKeyChange
    OnKeyUp = inputSecretKeyKeyUp
  end
  object chkBase64: TCheckBox
    Left = 559
    Top = 41
    Width = 58
    Height = 17
    Caption = 'Base64'
    TabOrder = 8
  end
end
