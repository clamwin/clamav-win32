/* ***** BEGIN LICENSE BLOCK *****
 * Version: MPL 1.1/GPL 2.0/LGPL 2.1
 *
 * The contents of this file are subject to the Mozilla Public License Version
 * 1.1 (the "License"); you may not use this file except in compliance with
 * the License. You may obtain a copy of the License at
 * http://www.mozilla.org/MPL/
 *
 * Software distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License
 * for the specific language governing rights and limitations under the
 * License.
 *
 * The Original Code is for Open Layer for Unicode (opencow).
 *
 * The Initial Developer of the Original Code is Brodie Thiesfield.
 * Portions created by the Initial Developer are Copyright (C) 2004
 * the Initial Developer. All Rights Reserved.
 *
 * Contributor(s):
 *
 * Alternatively, the contents of this file may be used under the terms of
 * either the GNU General Public License Version 2 or later (the "GPL"), or
 * the GNU Lesser General Public License Version 2.1 or later (the "LGPL"),
 * in which case the provisions of the GPL or the LGPL are applicable instead
 * of those above. If you wish to allow use of your version of this file only
 * under the terms of either the GPL or the LGPL, and not to allow others to
 * use your version of this file under the terms of the MPL, indicate your
 * decision by deleting the provisions above and replace them with the notice
 * and other provisions required by the GPL or the LGPL. If you do not delete
 * the provisions above, a recipient may use your version of this file under
 * the terms of any one of the MPL, the GPL or the LGPL.
 *
 * ***** END LICENSE BLOCK ***** */

// define these symbols so that we don't get dllimport linkage
// from the system headers
#define _ADVAPI32_

#include <windows.h>
#include <winreg.h>
#include <lmcons.h>
#include <limits.h>

#include "MbcsBuffer.h"

// ----------------------------------------------------------------------------
// API

// CryptAcquireContextW
BOOL WINAPI
CryptAcquireContextW(
    HCRYPTPROV *phProv,
    LPCWSTR szContainer,
    LPCWSTR szProvider,
    DWORD dwProvType,
    DWORD dwFlags
    )
{
    CMbcsBuffer mbcsContainer;
    if (!mbcsContainer.FromUnicode(szContainer))
        return ERROR_NOT_ENOUGH_MEMORY;

    CMbcsBuffer mbcsProvider;
    if (!mbcsProvider.FromUnicode(szProvider))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::CryptAcquireContextA(phProv, mbcsContainer, mbcsProvider, dwProvType, dwFlags);
}

// CryptEnumProvidersW
// CryptEnumProviderTypesW
// CryptGetDefaultProviderW
// CryptSetProviderExW
// CryptSetProviderW
// CryptSignHashW
// CryptVerifySignatureW
// GetCurrentHwProfileW

BOOL WINAPI
GetUserNameW(
    OUT LPWSTR lpBuffer,
    IN OUT LPDWORD nSize
    )
{
    CMbcsBuffer mbcsBuffer;
    DWORD dwBufSize = (DWORD) mbcsBuffer.BufferSize();
    DWORD dwResult = ::GetUserNameA(mbcsBuffer, &dwBufSize);
    if (!dwResult)
        return 0;

    // ensure the supplied buffer is big enough
    int nRequiredSize = ::MultiByteToWideChar(CP_ACP, 0, mbcsBuffer, dwBufSize, 0, 0);
    if (*nSize < (DWORD) nRequiredSize) {
        *nSize = (DWORD) nRequiredSize;
        ::SetLastError(ERROR_MORE_DATA);
        return 0;
    }

    ::MultiByteToWideChar(CP_ACP, 0, mbcsBuffer, dwBufSize, lpBuffer, *nSize);
    *nSize = (DWORD) nRequiredSize;
    return 1;
}

// IsTextUnicode

LONG APIENTRY
RegConnectRegistryW(
    IN LPCWSTR lpMachineName,
    IN HKEY hKey,
    OUT PHKEY phkResult
    )
{
    CMbcsBuffer mbcsMachineName;
    if (!mbcsMachineName.FromUnicode(lpMachineName))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegConnectRegistryA(mbcsMachineName, hKey, phkResult);
}

LONG APIENTRY
RegCreateKeyExW(
    IN HKEY hKey,
    IN LPCWSTR lpSubKey,
    IN DWORD Reserved,
    IN LPWSTR lpClass,
    IN DWORD dwOptions,
    IN REGSAM samDesired,
    IN LPSECURITY_ATTRIBUTES lpSecurityAttributes,
    OUT PHKEY phkResult,
    OUT LPDWORD lpdwDisposition
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    CMbcsBuffer mbcsClass;
    if (!mbcsClass.FromUnicode(lpClass))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegCreateKeyExA(hKey, mbcsSubKey, Reserved, mbcsClass, dwOptions,
        samDesired, lpSecurityAttributes, phkResult, lpdwDisposition);
}

LONG APIENTRY
RegCreateKeyW(
    IN HKEY hKey,
    IN LPCWSTR lpSubKey,
    OUT PHKEY phkResult
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegCreateKeyA(hKey, mbcsSubKey, phkResult);
}

LONG APIENTRY
RegDeleteKeyW(
    IN HKEY hKey,
    IN LPCWSTR lpSubKey
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegDeleteKeyA(hKey, mbcsSubKey);
}

LONG APIENTRY
RegDeleteValueW(
    IN HKEY hKey,
    IN LPCWSTR lpValueName
    )
{
    CMbcsBuffer mbcsValueName;
    if (!mbcsValueName.FromUnicode(lpValueName))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegDeleteValueA(hKey, mbcsValueName);
}

static bool isString(DWORD type)
{
    return type == REG_SZ || type == REG_EXPAND_SZ || type == REG_MULTI_SZ;
}

// The caller reserves two extra bytes after the payload.
static DWORD terminateString(char *text, DWORD bytes, DWORD type)
{
    if (!bytes || text[bytes - 1]) text[bytes++] = 0;
    if (type == REG_MULTI_SZ && (bytes < 2 || text[bytes - 2])) text[bytes++] = 0;
    return bytes;
}

static LONG queryValue(HKEY key, LPCSTR ansiName, LPDWORD reserved,
    LPDWORD type, LPBYTE data, LPDWORD size)
{
    CMbcsBuffer raw;
    if (data && !size) return ERROR_INVALID_PARAMETER;
    DWORD kind, bytes = 0;
    LONG err = RegQueryValueExA(key, ansiName, reserved, &kind, NULL, &bytes);
    if (err) return err;
    if (type) *type = kind;
    if (!size) return ERROR_SUCCESS;
    if (!data && !isString(kind)) {
        *size = bytes;
        return ERROR_SUCCESS;
    }

    // Both calls must report UTF-16 bytes, including embedded terminators.
    // Reserve room to terminate strings stored without their final NULs.
    do {
        if (bytes > INT_MAX - 2 || !raw.SetCapacity(bytes + 2))
            return ERROR_NOT_ENOUGH_MEMORY;
        DWORD available = raw.BufferSize() - 2;
        bytes = available;
        err = RegQueryValueExA(key, ansiName, reserved, &kind, (LPBYTE)raw.get(), &bytes);
        if (err == ERROR_MORE_DATA && bytes <= available) return err;
    } while (err == ERROR_MORE_DATA);
    if (err) return err;
    if (type) *type = kind;

    DWORD needed = bytes;
    if (isString(kind)) {
        bytes = terminateString(raw, bytes, kind);
        int chars = MultiByteToWideChar(CP_ACP, 0, raw, bytes, NULL, 0);
        if (!chars) return GetLastError();
        needed = (DWORD)chars * sizeof(WCHAR);
    }
    DWORD capacity = data ? *size : 0;
    *size = needed;
    if (!data) return ERROR_SUCCESS;
    if (capacity < needed) return ERROR_MORE_DATA;
    if (isString(kind)) {
        if (!MultiByteToWideChar(CP_ACP, 0, raw, bytes, (LPWSTR)data, needed / sizeof(WCHAR)))
            return GetLastError();
    } else {
        memcpy(data, raw.get(), bytes);
    }
    return ERROR_SUCCESS;
}

// Registry name lengths exclude the NUL. The destination capacity includes it.
static LONG decodeName(const char *text, LPWSTR dest, LPDWORD count)
{
    int needed = MultiByteToWideChar(CP_ACP, 0, text, -1, NULL, 0);
    if (!needed) return GetLastError();
    DWORD capacity = *count;
    *count = needed - 1;
    if (!dest) return ERROR_SUCCESS;
    if (capacity < (DWORD)needed) return ERROR_MORE_DATA;
    return MultiByteToWideChar(CP_ACP, 0, text, -1, dest, needed) ? ERROR_SUCCESS : GetLastError();
}

static bool reserveName(CMbcsBuffer& buf, DWORD chars)
{
    // Windows 9x ANSI code pages use at most two bytes per UTF-16 code unit.
    return chars <= (INT_MAX - 1) / 2 && buf.SetCapacity(chars * 2 + 1);
}

LONG APIENTRY
RegEnumKeyExW(HKEY key, DWORD index, LPWSTR name, LPDWORD nameSize,
    LPDWORD reserved, LPWSTR cls, LPDWORD classSize, PFILETIME modified)
{
    CMbcsBuffer ansiName, ansiClass;
    if (!name || !nameSize || (cls && !classSize)) return ERROR_INVALID_PARAMETER;
    if (!reserveName(ansiName, *nameSize) || (cls && !reserveName(ansiClass, *classSize)))
        return ERROR_NOT_ENOUGH_MEMORY;
    DWORD n = ansiName.BufferSize(), c = ansiClass.BufferSize();
    LONG err = RegEnumKeyExA(key, index, ansiName, &n, reserved,
        cls ? ansiClass.get() : NULL, classSize ? &c : NULL, modified);
    if (err) return err;
    err = decodeName(ansiName, name, nameSize);
    if (err || !classSize) return err;
    if (cls) return decodeName(ansiClass, cls, classSize);
    *classSize = c;
    return ERROR_SUCCESS;
}

LONG APIENTRY
RegEnumKeyW(HKEY key, DWORD index, LPWSTR name, DWORD capacity)
{
    return RegEnumKeyExW(key, index, name, &capacity, NULL, NULL, NULL, NULL);
}

LONG APIENTRY
RegEnumValueW(HKEY key, DWORD index, LPWSTR name, LPDWORD nameSize,
    LPDWORD reserved, LPDWORD type, LPBYTE data, LPDWORD size)
{
    CMbcsBuffer ansiName;
    if (!name || !nameSize || (data && !size)) return ERROR_INVALID_PARAMETER;
    if (!reserveName(ansiName, *nameSize)) return ERROR_NOT_ENOUGH_MEMORY;
    DWORD n = ansiName.BufferSize();
    LONG err = RegEnumValueA(key, index, ansiName, &n, reserved, type, NULL, NULL);
    if (err) return err;
    err = decodeName(ansiName, name, nameSize);
    if (err || !size) return err;
    return queryValue(key, ansiName, NULL, type, data, size);
}

LONG APIENTRY
RegLoadKeyW(
    IN HKEY    hKey,
    IN LPCWSTR  lpSubKey,
    IN LPCWSTR  lpFile
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    CMbcsBuffer mbcsFile;
    if (!mbcsFile.FromUnicode(lpFile))
        return ERROR_NOT_ENOUGH_MEMORY;

    // RegLoadKeyA doesn't support long file names, we do the conversion
    // ourselves so that we have a consistent interface
    DWORD dwResult = ::GetShortPathNameA(mbcsFile, mbcsFile, mbcsFile.BufferSize());
    if (dwResult < 1 || dwResult > (DWORD) mbcsFile.BufferSize())
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegLoadKeyA(hKey, mbcsSubKey, mbcsFile);
}

LONG APIENTRY
RegOpenKeyExW(
    IN HKEY hKey,
    IN LPCWSTR lpSubKey,
    IN DWORD ulOptions,
    IN REGSAM samDesired,
    OUT PHKEY phkResult
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegOpenKeyExA(hKey, mbcsSubKey, ulOptions, samDesired, phkResult);
}

LONG APIENTRY
RegOpenKeyW(
    IN HKEY hKey,
    IN LPCWSTR lpSubKey,
    OUT PHKEY phkResult
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegOpenKeyA(hKey, mbcsSubKey, phkResult);
}

LONG APIENTRY
RegQueryInfoKeyW(HKEY key, LPWSTR cls, LPDWORD classSize, LPDWORD reserved,
    LPDWORD keys, LPDWORD maxKey, LPDWORD maxClass, LPDWORD values,
    LPDWORD maxName, LPDWORD maxData, LPDWORD security, PFILETIME modified)
{
    CMbcsBuffer ansiClass;
    if (cls && !classSize) return ERROR_INVALID_PARAMETER;
    if (cls && !reserveName(ansiClass, *classSize)) return ERROR_NOT_ENOUGH_MEMORY;
    DWORD n = ansiClass.BufferSize();
    LONG err = RegQueryInfoKeyA(key, cls ? ansiClass.get() : NULL, classSize ? &n : NULL,
        reserved, keys, maxKey, maxClass, values, maxName, maxData, security, modified);
    if (err) return err;
    if (maxData) {
        // Allow for UTF-16 expansion and two missing terminators in stored strings.
        if (*maxData > MAXDWORD / sizeof(WCHAR) - 2) return ERROR_ARITHMETIC_OVERFLOW;
        *maxData = (*maxData + 2) * sizeof(WCHAR);
    }
    if (!classSize) return ERROR_SUCCESS;
    if (cls) return decodeName(ansiClass, cls, classSize);
    *classSize = n;
    return ERROR_SUCCESS;
}

LONG APIENTRY
RegQueryValueExW(HKEY key, LPCWSTR name, LPDWORD reserved,
    LPDWORD type, LPBYTE data, LPDWORD size)
{
    CMbcsBuffer ansiName;
    if (!ansiName.FromUnicode(name)) return ERROR_NOT_ENOUGH_MEMORY;
    return queryValue(key, ansiName, reserved, type, data, size);
}

LONG APIENTRY
RegQueryValueW(
    IN HKEY hKey,
    IN LPCWSTR lpSubKey,
    OUT LPWSTR lpValue,
    IN OUT PLONG   lpcbValue
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    CMbcsBuffer mbcsValue;
    if (lpValue) {
        if (!mbcsValue.SetCapacity(*lpcbValue))
            return ERROR_NOT_ENOUGH_MEMORY;
    }
    else {
        mbcsValue.SetNull();
    }

    LONG lValueSize = mbcsValue.BufferSize();
    LONG lResult = ::RegQueryValueA(hKey, mbcsSubKey, mbcsValue, &lValueSize);
    if (lResult != ERROR_SUCCESS)
        return lResult;

    if (!mbcsValue) {
        *lpcbValue = lValueSize;
        return lResult;
    }

    int nChars = ::MultiByteToWideChar(CP_ACP, 0, mbcsValue, lValueSize, lpValue, *lpcbValue);
    *lpcbValue = nChars; // include null terminator

    return lResult;
}

LONG APIENTRY
RegReplaceKeyW(
    IN HKEY     hKey,
    IN LPCWSTR  lpSubKey,
    IN LPCWSTR  lpNewFile,
    IN LPCWSTR  lpOldFile
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    CMbcsBuffer mbcsNewFile;
    if (!mbcsNewFile.FromUnicode(lpNewFile))
        return ERROR_NOT_ENOUGH_MEMORY;

    CMbcsBuffer mbcsOldFile;
    if (!mbcsOldFile.FromUnicode(lpOldFile))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegReplaceKeyA(hKey, mbcsSubKey, mbcsNewFile, mbcsOldFile);
}

LONG APIENTRY
RegSaveKeyW(
    IN HKEY hKey,
    IN LPCWSTR lpFile,
    IN LPSECURITY_ATTRIBUTES lpSecurityAttributes
    )
{
    CMbcsBuffer mbcsFile;
    if (!mbcsFile.FromUnicode(lpFile))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegSaveKeyA(hKey, mbcsFile, lpSecurityAttributes);
}

LONG APIENTRY
RegSetValueExW(HKEY key, LPCWSTR name, DWORD reserved,
    DWORD type, const BYTE *data, DWORD size)
{
    CMbcsBuffer ansiName, encoded;
    if (!ansiName.FromUnicode(name)) return ERROR_NOT_ENOUGH_MEMORY;
    if (!isString(type)) return RegSetValueExA(key, ansiName, reserved, type, data, size);
    int bytes = 0;
    if (size) {
        if (!data || size % sizeof(WCHAR)) return ERROR_INVALID_DATA;
        int chars = size / sizeof(WCHAR);
        bytes = WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)data, chars, NULL, 0, NULL, NULL);
        if (!bytes) return GetLastError();
        if (bytes > INT_MAX - 2 || !encoded.SetCapacity(bytes + 2))
            return ERROR_NOT_ENOUGH_MEMORY;
        if (!WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)data, chars, encoded, bytes, NULL, NULL))
            return GetLastError();
    }
    size = terminateString(encoded, bytes, type);
    return RegSetValueExA(key, ansiName, reserved, type, (const BYTE *)encoded.get(), size);
}

LONG APIENTRY
RegSetValueW(
    IN HKEY hKey,
    IN LPCWSTR lpSubKey,
    IN DWORD dwType,
    IN LPCWSTR lpData,
    IN DWORD cbData
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    CMbcsBuffer mbcsData;
    if (!mbcsData.FromUnicode(lpData))
        return ERROR_NOT_ENOUGH_MEMORY;
    cbData = ::lstrlenA(mbcsData);

    return ::RegSetValueA(hKey, mbcsSubKey, dwType, mbcsData, cbData);
}

LONG APIENTRY
RegUnLoadKeyW(
    IN HKEY    hKey,
    IN LPCWSTR lpSubKey
    )
{
    CMbcsBuffer mbcsSubKey;
    if (!mbcsSubKey.FromUnicode(lpSubKey))
        return ERROR_NOT_ENOUGH_MEMORY;

    return ::RegUnLoadKeyA(hKey, mbcsSubKey);
}
