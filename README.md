# Textcrypter

A lightweight Windows text encryption and decryption utility built in **C++Builder 10.1 Berlin** (targeting Win32 / Windows XP and newer, using the classic `bcc32` compiler and VCL). It dynamically loads OpenSSL's `libcrypto` DLL at runtime rather than linking statically, caches loaded function pointers per session, displays which DLL was loaded and its version metadata, and supports both Hex and optional Base64 output/input formatting.

## Features

* **Dynamic OpenSSL (`libcrypto`) Loading:** Automatically scans candidate DLL names (`libcrypto-4.dll`, `libcrypto-3.dll`, `libcrypto-1_1.dll`, `libcrypto.dll`) next to the executable (with fallback to the standard Windows DLL search path) via `LoadLibraryW` and `GetProcAddress`.
* **Cached Crypto Session (`CryptoSession`):** Loads the DLL and resolves `EVP_*` function pointers once per session instead of reloading/unloading on every operation, with explicit `EnsureLoaded`, `ReloadCryptoDLL`, `UnloadCryptoDLL`, and `GetLoadedDllName` helpers.
* **Loaded DLL & Version Inspection:** Displays the active DLL filename on the main form and reads version resource metadata (`FileDescription`, `FileVersion`, `ProductName`, `CompanyName`) for both the executable and the loaded DLL in the **About** dialog.
* **Dynamic Cipher Enumeration & Key Length Hint:** Populates available ciphers from `EVP_CIPHER_do_all_sorted` and updates the required key size (in bytes and bits) when changing the selected cipher.
* **Optional Base64 Transcoding:** Defaults to Hex (`BinToHex` / `HexToBin`) and supports toggling Base64 encoding/decoding (`useBase64` parameter / `chkBase64` checkbox) so Base64 decoding happens before EVP decryption and encoding happens after EVP encryption.
* **Classic `bcc32` / Win32 Compatibility:** Avoids C++11 features like `nullptr` (uses `NULL`) and uses VCL/RTL types such as `UnicodeString`, `AnsiString`, `UTF8String`, and `TBytes` alongside standard containers.

## Project Structure

* `Main.h` / `Main.cpp` / `Main.dfm` — Main VCL form (`TMainForm`), UI controls (plain/encrypted memos, cipher selector, secret key field, Base64 checkbox, About button, and loaded DLL label), and event handlers.
* `CryptoHelper.h` / `CryptoHelper.cpp` — `OpenSSLCrypto` class and internal `CryptoSession` managing dynamic DLL loading, `EVP_*` function resolution, cipher listing, key length lookup, encryption/decryption, and Hex/Base64 encoding/decoding.

## Building in C++Builder 10.1 Berlin

1. Open the project in **RAD Studio / C++Builder 10.1 Berlin** (Win32 target, classic `bcc32` compiler).
2. Ensure `Main.h` declares any form helpers/event handlers referenced in `Main.cpp` (such as `SyncLoadedDllLabel` and `chkBase64Click`) and that the corresponding controls (`chkBase64`, `lblCryptoLib` / `lblLoadedDll`, `inputSelectedCipher`, `lblRequiredKeyLen`, `MemoPlain`, `MemoEncrypted`, `inputSecretKey`, `lblRemaining`) are present on the form.
3. Build and run the project.
4. Place a compatible OpenSSL `libcrypto` DLL (for example `libcrypto-4.dll` or `libcrypto-3.dll`) in the same directory as the built `.exe` or somewhere on the DLL search path.

## Usage

1. Launch the application; the cipher list is populated from the loaded `libcrypto` DLL and the active DLL filename is shown on the form.
2. Select a cipher from the dropdown to view its required key length, and enter or adjust the secret key (the character count indicator updates as you type).
3. Check **Base64** if you want Base64-encoded ciphertext instead of the default Hex output.
4. Enter plaintext in the left memo and click **Encrypt →** to write ciphertext to the right memo, or enter ciphertext in the right memo and click **← Decrypt** to decrypt back into the left memo.
5. Click **About** to view file version details for both the executable and the `libcrypto` DLL.