#include "AtomMC.h"
#include "atomemulator.h"
#include "kernel.h"

#include <stdarg.h>
#include <circle/util.h>
#include <circle/fs/fat/fatfs.h>
#include <circle/logger.h>

const char *const s_CoreFolderNames[4] = {
    "SD:/Gera/", "SD:/Rola/", "SD:/Kevo/", "SD:/Towa/"};

    /*
Rom gepatched op gebruik van MMC op page #B5XX ipv #B400
Offset 0x0007C1: STA $B403 -> STA $B503
Offset 0x0007D1: STA $B403 -> STA $B503
Offset 0x0007EE: LDA $B402 -> LDA $B502
Offset 0x000821: LDA $B402 -> LDA $B502
Offset 0x000834: STA $B400 -> STA $B500
Offset 0x00083E: LDA $B400 -> LDA $B500
Offset 0x00085D: LDA $B402 -> LDA $B502
Offset 0x000A16: LDA $B402 -> LDA $B502
Offset 0x000A24: LDA $B402 -> LDA $B502
Offset 0x000A37: STA $B403 -> STA $B503
Offset 0x000A40: STA $B403 -> STA $B503
Offset 0x000A49: STA $B403 -> STA $B503
Offset 0x000A52: STA $B403 -> STA $B503
Offset 0x000A5B: STA $B403 -> STA $B503
Offset 0x000A65: STA $B400 -> STA $B500
Offset 0x000A6F: LDA $B400 -> LDA $B500
Offset 0x000A82: STA $B403 -> STA $B503
Offset 0x000A9C: STA $B403 -> STA $B503
Offset 0x000AB3: STA $B403 -> STA $B503
Offset 0x000ABC: STA $B403 -> STA $B503
Offset 0x000AC5: STA $B403 -> STA $B503
Offset 0x000ACE: STA $B403 -> STA $B503
Offset 0x000AD7: STA $B403 -> STA $B503
Offset 0x000AE1: STA $B400 -> STA $B500
Offset 0x000AEB: LDA $B400 -> LDA $B500
Offset 0x000AF9: STA $B403 -> STA $B503
Offset 0x000B0A: STA $B403 -> STA $B503
Offset 0x000B1C: STA $B401 -> STA $B501
Offset 0x000B2B: STA $B401 -> STA $B501
Offset 0x000B34: STA $B400 -> STA $B500
Offset 0x000B3E: LDA $B400 -> LDA $B500
Offset 0x000B44: STA $B400 -> STA $B500
Offset 0x000B4E: LDA $B400 -> LDA $B500
Offset 0x000B53: STA $B403 -> STA $B503
Offset 0x000B7A: STA $B400 -> STA $B500
Offset 0x000B81: LDA $B400 -> LDA $B500
Offset 0x000B88: LDA $B400 -> LDA $B500
Offset 0x000B8E: STA $B400 -> STA $B500
Offset 0x000B9B: STA $B400 -> STA $B500
Offset 0x000BE7: STA $B400 -> STA $B500
Offset 0x000BF5: LDA $B400 -> LDA $B500
Offset 0x0125FE: STA $B400 -> STA $B500
Offset 0x012604: STA $B401 -> STA $B501
Offset 0x01260A: STA $B403 -> STA $B503
Offset 0x012613: LDA $B402 -> LDA $B502
Offset 0x012629: LDA $B400 -> LDA $B500
Offset 0x012637: LDA $B400 -> LDA $B500
Offset 0x019137: LDA $B402 -> LDA $B502
Offset 0x01943C: STA $B400 -> STA $B500
Offset 0x019446: LDA $B400 -> LDA $B500
Offset 0x01944E: STA $B400 -> STA $B500
Offset 0x019456: STA $B400 -> STA $B500
Offset 0x019462: LDA $B402 -> LDA $B502
Offset 0x019470: LDA $B402 -> LDA $B502
Offset 0x019491: STA $B400 -> STA $B500
Offset 0x019497: LDA $B400 -> LDA $B500
Offset 0x01949B: STA $B401 -> STA $B501
Offset 0x0194A3: STA $B400 -> STA $B500
Offset 0x0196C9: STA $B403 -> STA $B503
Offset 0x0196D6: STA $B403 -> STA $B503
Offset 0x01972F: STA $B401 -> STA $B501
Offset 0x019742: LDA $B402 -> LDA $B502
Offset 0x01978B: STA $B403 -> STA $B503
Offset 0x019793: STA $B401 -> STA $B501
    */

// ---------------------------------------------------------------------------
// Hardware Register & Command Definitions
// ---------------------------------------------------------------------------
#define ADDRESS_MASK 0x07

#define CMD_REG 0x00
#define LATCH_REG 0x01
#define READ_DATA_REG 0x02
#define WRITE_DATA_REG 0x03
#define STATUS_REG 0x04

#define CMD_DIR_OPEN 0x00
#define CMD_DIR_READ 0x01
#define CMD_DIR_CWD 0x02
#define CMD_DIR_MKDIR 0x04
#define CMD_DIR_RMDIR 0x05
#define CMD_RENAME 0x08

#define CMD_FILE_CLOSE 0x10
#define CMD_FILE_OPEN_READ 0x11
#define CMD_FILE_OPEN_IMG 0x12
#define CMD_FILE_OPEN_WRITE 0x13
#define CMD_FILE_DELETE 0x14
#define CMD_FILE_GETINFO 0x15
#define CMD_FILE_SEEK 0x16
#define CMD_FILE_OPEN_RAF 0x17

#define CMD_INIT_READ 0x20
#define CMD_INIT_WRITE 0x21
#define CMD_READ_BYTES 0x22
#define CMD_WRITE_BYTES 0x23
#define CMD_EXEC_PACKET 0x3F

#define CMD_LOAD_PARAM 0x40
#define CMD_GET_IMG_STATUS 0x41
#define CMD_GET_IMG_NAME 0x42
#define CMD_READ_IMG_SEC 0x43
#define CMD_WRITE_IMG_SEC 0x44
#define CMD_SER_IMG_INFO 0x45
#define CMD_VALID_IMG_NAMES 0x46
#define CMD_IMG_UNMOUNT 0x47

#define CMD_GET_CARD_TYPE 0x80
#define CMD_GET_FW_VER 0xE0
#define CMD_GET_BL_VER 0xE1
#define CMD_GET_CFG_BYTE 0xF0
#define CMD_SET_CFG_BYTE 0xF1
#define CMD_READ_AUX 0xFD
#define CMD_GET_HEARTBEAT 0xFE

#define STATUS_OK 0x3F
#define STATUS_COMPLETE 0x40
#define STATUS_EOF 0x60
#define STATUS_BUSY 0x80

#define ERROR_NO_DATA 0x08
#define ERROR_TOO_MANY_OPEN 0x12
#define FILENUM_OFFSET 0x20
#define EE_SYSFLAGS 0xFF

#ifndef COM_RE
#define COM_RE 0x4552
#endif
#ifndef COM_WE
#define COM_WE 0x4557
#endif

// ---------------------------------------------------------------------------
// Standalone File Loader
// ---------------------------------------------------------------------------
void AtoMMC_LoadFile(const char *pFilename, uint16_t address)
{
    CKernel *pKernel = CKernel::Get();
    if (!pKernel)
        return;

    CFATFileSystem *pFS = pKernel->GetFileSystem();
    unsigned nActiveCore = pKernel->GetCurrentCore();
    CAtomEmulator *pEmulator = pKernel->GetEmulator(nActiveCore);

    if (!pFS || !pEmulator)
        return;

    const char *pName = pFilename;
    if (pName[0] == '/')
    {
        pName++;
    }

    uint8_t *pRam = pEmulator->GetRAM();

    unsigned hFile = pFS->FileOpen(pName);
    if (hFile != 0)
    {
        pFS->FileRead(hFile, &pRam[address], 0xFFFF);
        pFS->FileClose(hFile);
    }
    else
    {
        CLogger::Get()->Write("AtomMC", LogError, "Kan bestand %s niet openen", pName);
    }
}

// ---------------------------------------------------------------------------
// Constructor & Destructor
// ---------------------------------------------------------------------------
CAtomMC::CAtomMC()
    : m_pEmulator(nullptr),
      m_cardType(1),
      m_blVersion(0x13),
      m_configByte(0),
      m_atomToMMC(0),
      m_mmcToAtom(0),
      m_byteValueLatch(0),
      m_latchedAddress(0),
      m_latchedAddressLast(0),
      m_latchedAtomAddr(0),
      m_latchedData(0),
      m_wasWrite(0),
      m_fileNum(-1),
      m_globalAmount(0),
      m_globalIndex(0),
      m_globalDataPresent(0),
      m_pOpenfile(nullptr)
{
    memset(m_wildPattern, 0, sizeof(m_wildPattern));
    memset(m_currentPath, 0, sizeof(m_currentPath));
    memset(m_baseMMCPath, 0, sizeof(m_baseMMCPath));
    memset(m_eePath, 0, sizeof(m_eePath));
    memset(m_globalData, 0, sizeof(m_globalData));
    memset(m_windowData, 0, sizeof(m_windowData));
    memset(m_eeprom, 0xFF, sizeof(m_eeprom));
    memset(m_driveInfo, 0xFF, sizeof(m_driveInfo));
    memset(&info, 0, sizeof(info));
}

CAtomMC::~CAtomMC()
{
    Finalize();
}

void CAtomMC::SetEmulator(CAtomEmulator *pEmulator)
{
    m_pEmulator = pEmulator;
}

bool CAtomMC::Initialize(const char *pFolderPath)
{
    CLogger::Get()->Write("AtomMMC", LogNotice, "Init MMC met pad: '%s'", pFolderPath);

    FRESULT res = f_opendir(&m_dir, pFolderPath);
    if (res != FR_OK)
    {
        CLogger::Get()->Write("AtomMMC", LogError, "FOUT: f_opendir faalt op '%s' met code %d", pFolderPath, res);
        m_bCardPresent = false;
        return false;
    }

    f_closedir(&m_dir);
    m_bCardPresent = true;
    return true;
}

void CAtomMC::Reset()
{
    m_globalIndex = 0;
    m_globalAmount = 0;
    m_globalDataPresent = 0;
    m_fileNum = -1;
    m_currentPath[0] = '\0';
}

void CAtomMC::Finalize()
{
    SaveEE();
}

void CAtomMC::LoadEE()
{
    memset(m_eeprom, 0xFF, EESIZE);
}

void CAtomMC::SaveEE()
{
}

// ---------------------------------------------------------------------------
// Bus Interface (Read / Write / Process)
// ---------------------------------------------------------------------------
uint8_t CAtomMC::Read(uint16_t addr)
{
    (void)addr;
    m_wasWrite = 0;
    uint8_t current = m_mmcToAtom;
    Process();
    return current;
}

void CAtomMC::Write(uint16_t addr, uint8_t data)
{
    m_wasWrite = 1;
    m_latchedAtomAddr = (addr & 0x0F);
    m_atomToMMC = data;
    Process();
}

void CAtomMC::Process()
{
    uint8_t received;
    static uint8_t heartbeat = 0x55;

    m_latchedAddressLast = m_latchedAtomAddr;
    if (m_wasWrite)
    {
        m_latchedAddress = m_latchedAddressLast;
    }

    switch (m_latchedAddress & ADDRESS_MASK)
    {
    case CMD_REG:
        if (m_wasWrite)
        {
            m_latchedData = m_atomToMMC;
            received = m_latchedData;

            if ((received & 0x98) == 0x10)
            {
                m_fileNum = (received >> 5) & 3;
                received &= 0x9F;
            }

            if ((received & 0xF0) == 0x20)
            {
                m_fileNum = (received >> 2) & 3;
                received &= 0xF3;
            }

            m_mmcToAtom = STATUS_BUSY;

            if (received == CMD_DIR_OPEN)
                WfnDirectoryOpen();
            else if (received == CMD_DIR_READ)
                WfnDirectoryRead();
            else if (received == CMD_DIR_CWD)
                WfnSetCWDirectory();
            else if (received == CMD_DIR_MKDIR)
                WfnDirectoryCreate();
            else if (received == CMD_DIR_RMDIR)
                WfnDirectoryDelete();
            else if (received == CMD_RENAME)
                WfnRename();
            else if (received == CMD_FILE_CLOSE)
                WfnFileClose();
            else if (received == CMD_FILE_OPEN_READ)
                WfnFileOpenRead();
            else if (received == CMD_FILE_OPEN_IMG)
                WfnOpenSDDOSImg();
            else if (received == CMD_FILE_OPEN_WRITE)
                WfnFileOpenWrite();
            else if (received == CMD_FILE_OPEN_RAF)
                WfnFileOpenRAF();
            else if (received == CMD_FILE_DELETE)
                WfnFileDelete();
            else if (received == CMD_FILE_GETINFO)
                WfnFileGetInfo();
            else if (received == CMD_FILE_SEEK)
                WfnFileSeek();
            else if (received == CMD_INIT_READ)
            {
                m_mmcToAtom = m_globalData[0];
                m_globalIndex = 1;
                m_latchedAddress = READ_DATA_REG;
            }
            else if (received == CMD_INIT_WRITE)
            {
                m_globalIndex = 0;
                m_globalDataPresent = 0;
            }
            else if (received == CMD_READ_BYTES)
            {
                m_globalAmount = m_byteValueLatch;
                WfnFileRead();
            }
            else if (received == CMD_WRITE_BYTES)
            {
                m_globalAmount = m_byteValueLatch;
                WfnFileWrite();
            }
            else if (received == CMD_EXEC_PACKET)
                WfnExecuteArbitrary();
            else if (received == CMD_GET_IMG_STATUS)
                m_mmcToAtom = m_driveInfo[m_byteValueLatch & 3].attribs;
            else if (received == CMD_GET_IMG_NAME)
                WfnGetSDDOSImgNames();
            else if (received == CMD_READ_IMG_SEC)
                WfnReadSDDOSSect();
            else if (received == CMD_WRITE_IMG_SEC)
                WfnWriteSDDOSSect();
            else if (received == CMD_SER_IMG_INFO)
                WfnSerialiseSDDOSDrives();
            else if (received == CMD_VALID_IMG_NAMES)
                WfnValidateSDDOSDrives();
            else if (received == CMD_IMG_UNMOUNT)
                WfnUnmountSDDOSImg();
            else if (received == CMD_GET_CARD_TYPE)
                m_mmcToAtom = m_cardType;
            else if (received == CMD_GET_FW_VER)
                m_mmcToAtom = (2 << 4) | 13;
            else if (received == CMD_GET_BL_VER)
                m_mmcToAtom = m_blVersion;
            else if (received == CMD_GET_CFG_BYTE)
                m_mmcToAtom = m_configByte;
            else if (received == CMD_SET_CFG_BYTE)
            {
                m_configByte = m_byteValueLatch;
                m_eeprom[EE_SYSFLAGS] = m_configByte;
                SaveEE();
                m_mmcToAtom = STATUS_OK;
            }
            else if (received == CMD_READ_AUX)
                m_mmcToAtom = m_latchedAddress;
            else if (received == CMD_GET_HEARTBEAT)
            {
                m_mmcToAtom = heartbeat;
                heartbeat ^= 0xFF;
            }
        }
        break;

    case READ_DATA_REG:
        m_mmcToAtom = m_globalData[(int)m_globalIndex];
        m_globalIndex++;
        break;

    case WRITE_DATA_REG:
        if (m_wasWrite)
        {
            m_latchedData = m_atomToMMC;
            m_globalData[m_globalIndex] = m_latchedData;
            m_globalIndex++;
            m_globalDataPresent = 1;
        }
        break;

    case LATCH_REG:
        if (m_wasWrite)
        {
            m_latchedData = m_atomToMMC;
            m_byteValueLatch = m_latchedData;
            m_mmcToAtom = m_byteValueLatch;
        }
        break;
    }
}

// ---------------------------------------------------------------------------
// Path & Filename Helpers
// ---------------------------------------------------------------------------
CString CAtomMC::GetFullPath(const char *pSubPath)
{
    CString fullPath;
    if (!m_pEmulator)
    {
        return fullPath;
    }

    fullPath.Format("%s", s_CoreFolderNames[m_pEmulator->GetCoreID()]);

    if (m_currentPath[0] != '\0')
    {
        fullPath += m_currentPath;
        fullPath += "/";
    }

    if (pSubPath != nullptr && pSubPath[0] != '\0')
    {
        if (pSubPath[0] == '/')
        {
            fullPath.Format("%s%s", s_CoreFolderNames[m_pEmulator->GetCoreID()], pSubPath + 1);
        }
        else
        {
            fullPath += pSubPath;
        }
    }

    return fullPath;
}

int CAtomMC::WildCmp(const char *wild, const char *string)
{
    const char *cp = nullptr;
    const char *mp = nullptr;

    while ((*string) && (*wild != '*'))
    {
        if ((*wild != *string) && (*wild != '?'))
            return 0;
        wild++;
        string++;
    }

    while (*string)
    {
        if (*wild == '*')
        {
            if (!*++wild)
                return 1;
            mp = wild;
            cp = string + 1;
        }
        else if ((*wild == *string) || (*wild == '?'))
        {
            wild++;
            string++;
        }
        else
        {
            wild = mp;
            string = cp++;
        }
    }

    while (*wild == '*')
        wild++;
    return !*wild;
}

void CAtomMC::GetWildcard()
{
    size_t dataLen = strlen((const char *)m_globalData);
    size_t Idx = 0;
    int WildPos = -1;
    int LastSlash = -1;

    while ((Idx < dataLen) && (WildPos < 0))
    {
        if ((m_globalData[Idx] == '?') || (m_globalData[Idx] == '*'))
        {
            WildPos = (int)Idx;
        }

        if ((m_globalData[Idx] == '\\') || (m_globalData[Idx] == '/'))
        {
            LastSlash = (int)Idx;
        }

        Idx++;
    }

    constexpr size_t WILD_LEN = sizeof(m_wildPattern) - 1;

    if (WildPos > -1)
    {
        if (LastSlash > -1)
        {
            m_globalData[LastSlash] = 0x00;
            strncpy(m_wildPattern, (const char *)&m_globalData[LastSlash + 1], WILD_LEN);
            m_wildPattern[WILD_LEN] = '\0';
        }
        else
        {
            strncpy(m_wildPattern, (const char *)m_globalData, WILD_LEN);
            m_wildPattern[WILD_LEN] = '\0';
            m_globalData[0] = 0x00;
        }
    }
    else
    {
        strncpy(m_wildPattern, "*", WILD_LEN);
        m_wildPattern[WILD_LEN] = '\0';
    }
}

// ---------------------------------------------------------------------------
// Directory Handlers
// ---------------------------------------------------------------------------
void CAtomMC::WfnDirectoryOpen()
{
    GetWildcard();

    CString fullPath;
    fullPath.Format("%s%s", s_CoreFolderNames[m_pEmulator->GetCoreID()], m_currentPath);

    FRESULT res = f_opendir(&m_dir, fullPath);
    if (res != FR_OK)
    {
        m_mmcToAtom = STATUS_COMPLETE | res;
        return;
    }

    m_mmcToAtom = STATUS_OK;
}

void CAtomMC::WfnSetCWDirectory()
{
    // FIX CWD: absolute paden beginnen bij de eigen core-root, relatieve bij
    // de huidige map. Bouw eerst een kandidaat; een mislukte CWD verandert niets.
    char candidate[MAXPATH + 1] = {};
    const char *input = (const char *)m_globalData;
    size_t inputLength = 0;
    while (inputLength < sizeof(m_globalData) && input[inputLength] != '\0')
        ++inputLength;
    if (inputLength == sizeof(m_globalData))
    {
        m_mmcToAtom = STATUS_COMPLETE | FR_INVALID_NAME;
        return;
    }

    size_t used = 0;
    if (inputLength != 0 && input[0] != '/')
    {
        used = strlen(m_currentPath);
        memcpy(candidate, m_currentPath, used + 1);
    }

    // Normaliseer componenten, zonder leidende/dubbele slash in m_currentPath.
    // '..' stopt bij de eigen core-root, ook in een samengesteld pad.
    for (size_t pos = 0; pos < inputLength;)
    {
        while (pos < inputLength && input[pos] == '/')
            ++pos;
        const size_t begin = pos;
        while (pos < inputLength && input[pos] != '/')
            ++pos;
        const size_t length = pos - begin;
        if (length == 0 || (length == 1 && input[begin] == '.'))
            continue;
        if (length == 2 && input[begin] == '.' && input[begin + 1] == '.')
        {
            while (used != 0 && candidate[used - 1] != '/')
                --used;
            if (used != 0)
                --used;
            candidate[used] = '\0';
            continue;
        }
        const size_t separator = used != 0 ? 1 : 0;
        if (used + separator + length > MAXPATH)
        {
            m_mmcToAtom = STATUS_COMPLETE | FR_INVALID_NAME;
            return;
        }
        if (separator)
            candidate[used++] = '/';
        memcpy(candidate + used, input + begin, length);
        used += length;
        candidate[used] = '\0';
    }

    CString fullPath;
    fullPath.Format("%s%s", s_CoreFolderNames[m_pEmulator->GetCoreID()], candidate);
    DIR testDir;
    FRESULT res = f_opendir(&testDir, fullPath);
    if (res == FR_OK)
    {
        f_closedir(&testDir);
        memcpy(m_currentPath, candidate, used + 1);
        m_mmcToAtom = STATUS_OK;
    }
    else
    {
        m_mmcToAtom = STATUS_COMPLETE | res;
    }
}

void CAtomMC::WfnDirectoryRead()
{
    FILINFO *filinfo = &filinfodata[0];

    while (1)
    {
        char n = 0;
        FRESULT res = f_readdir(&m_dir, filinfo);
        if (res != FR_OK || !filinfo->fname[0])
        {
            m_mmcToAtom = STATUS_COMPLETE | res;
            return;
        }

        if (WildCmp(m_wildPattern, filinfo->fname))
        {
            char len = (char)strlen(filinfo->fname);

            if (filinfo->fattrib & AM_DIR)
            {
                n = 1;
                m_globalData[0] = '<';
            }

            strcpy((char *)&m_globalData[(int)n], (const char *)filinfo->fname);

            if (filinfo->fattrib & AM_DIR)
            {
                m_globalData[len + 1] = '>';
                m_globalData[len + 2] = 0;
                len += 2;
            }

            m_globalData[len + 1] = filinfo->fattrib;
            memcpy(&m_globalData[len + 2], (void *)&(filinfo->fsize), sizeof(DWORD));

            m_mmcToAtom = STATUS_OK;
            return;
        }
    }
}

void CAtomMC::WfnDirectoryCreate()
{
    CString fullPath = GetFullPath((const char *)m_globalData);
    FRESULT res = f_mkdir((const char *)fullPath);
    m_mmcToAtom = STATUS_COMPLETE | res;
}

void CAtomMC::WfnDirectoryDelete()
{
    CString fullPath = GetFullPath((const char *)m_globalData);
    FRESULT res = f_unlink((const char *)fullPath);
    m_mmcToAtom = STATUS_COMPLETE | res;
}

void CAtomMC::WfnRename()
{
    const char *pFrom = (const char *)m_globalData;
    const char *pTo = pFrom + strlen(pFrom) + 1;

    CString fullPathFrom = GetFullPath(pFrom);
    CString fullPathTo = GetFullPath(pTo);

    FRESULT res = f_rename((const char *)fullPathFrom, (const char *)fullPathTo);
    m_mmcToAtom = STATUS_COMPLETE | res;
}

// ---------------------------------------------------------------------------
// File I/O Handlers
// ---------------------------------------------------------------------------
void CAtomMC::WfnFileOpenRead()
{
    uint8_t m_res = fileOpen(FA_OPEN_EXISTING | FA_READ);

    if (m_fileNum >= 0 && m_fileNum < 4)
    {
        FILINFO *filinfo = &filinfodata[m_fileNum];
        GetFileInfoSpecial(filinfo);
    }

    m_mmcToAtom = STATUS_COMPLETE | m_res;
}

void CAtomMC::WfnFileOpenWrite()
{
    uint8_t result = fileOpen(FA_CREATE_NEW | FA_WRITE);
    m_mmcToAtom = STATUS_COMPLETE | result;
}

void CAtomMC::WfnFileOpenRAF()
{
    uint8_t result = fileOpen(FA_OPEN_ALWAYS | FA_WRITE);
    m_mmcToAtom = STATUS_COMPLETE | result;
}

void CAtomMC::WfnFileGetInfo()
{
    if (m_fileNum < 0 || m_fileNum >= 4)
    {
        m_mmcToAtom = STATUS_OK;
        return;
    }

    FIL *fil = &fildata[m_fileNum];
    FILINFO *filinfo = &filinfodata[m_fileNum];

    union
    {
        DWORD dword;
        char byte[4];
    } dwb;

    dwb.dword = f_size(fil);
    m_globalData[0] = dwb.byte[0];
    m_globalData[1] = dwb.byte[1];
    m_globalData[2] = dwb.byte[2];
    m_globalData[3] = dwb.byte[3];

    dwb.dword = 0;
    m_globalData[4] = dwb.byte[0];
    m_globalData[5] = dwb.byte[1];
    m_globalData[6] = dwb.byte[2];
    m_globalData[7] = dwb.byte[3];

    dwb.dword = fil->fptr;
    m_globalData[8] = dwb.byte[0];
    m_globalData[9] = dwb.byte[1];
    m_globalData[10] = dwb.byte[2];
    m_globalData[11] = dwb.byte[3];

    m_globalData[12] = filinfo->fattrib & 0x3F;

    m_mmcToAtom = STATUS_OK;
}

void CAtomMC::WfnFileRead()
{
    if (m_fileNum < 0 || m_fileNum >= 4)
    {
        m_mmcToAtom = STATUS_COMPLETE | 1;
        return;
    }

    FIL *fil = &fildata[m_fileNum];
    UINT read = 0;

    if (m_globalAmount == 0)
    {
        m_globalAmount = 256;
    }

    int ret = f_read(fil, m_globalData, m_globalAmount, &read);

    if (m_fileNum > 0 && ret == 0 && m_globalAmount != read)
    {
        m_mmcToAtom = STATUS_EOF;
    }
    else
    {
        m_mmcToAtom = STATUS_COMPLETE | ret;
    }
}

void CAtomMC::WfnFileWrite()
{
    if (m_fileNum < 0 || m_fileNum >= 4)
    {
        m_mmcToAtom = STATUS_COMPLETE | 1;
        return;
    }

    FIL *fil = &fildata[m_fileNum];
    UINT written = 0;

    if (m_globalAmount == 0)
    {
        m_globalAmount = 256;
    }

    FRESULT res = f_write(fil, (void *)m_globalData, m_globalAmount, &written);
    m_mmcToAtom = STATUS_COMPLETE | res;
}

void CAtomMC::WfnFileClose()
{
    if (m_fileNum >= 0 && m_fileNum < 4)
    {
        f_close(&fildata[m_fileNum]);
    }
    m_pOpenfile = nullptr;
    m_mmcToAtom = STATUS_COMPLETE;
}

void CAtomMC::WfnFileDelete()
{
    if (m_fileNum >= 0 && m_fileNum < 4)
    {
        f_close(&fildata[m_fileNum]);
    }

    CString fullPath = GetFullPath((const char *)&m_globalData[0]);
    FRESULT res = f_unlink((const char *)fullPath);
    m_mmcToAtom = STATUS_COMPLETE | res;
}

void CAtomMC::WfnFileSeek()
{
    if (m_fileNum < 0 || m_fileNum >= 4)
    {
        m_mmcToAtom = STATUS_COMPLETE | 1;
        return;
    }

    FIL *fil = &fildata[m_fileNum];

    union
    {
        DWORD dword;
        char byte[4];
    } dwb;

    dwb.byte[0] = m_globalData[0];
    dwb.byte[1] = m_globalData[1];
    dwb.byte[2] = m_globalData[2];
    dwb.byte[3] = m_globalData[3];

    FRESULT res = f_lseek(fil, dwb.dword);
    m_mmcToAtom = STATUS_COMPLETE | res;
}

// ---------------------------------------------------------------------------
// AtoMMC Packet & EEPROM Emulation
// ---------------------------------------------------------------------------
void CAtomMC::WfnExecuteArbitrary()
{
    if (m_globalAmount == 0 && m_globalDataPresent == 0)
    {
        m_mmcToAtom = STATUS_COMPLETE | ERROR_NO_DATA;
        return;
    }

    WORD cmdWord = ((WORD)m_globalData[1] << 8) | m_globalData[0];

    switch (cmdWord)
    {
    case COM_RE:
    {
        WORD start = (WORD)m_globalData[2];
        WORD end = start + (WORD)m_globalData[3];

        WORD i, n = 0;
        for (i = start; i < end; ++i, ++n)
        {
            m_globalData[n] = (i < EESIZE) ? m_eeprom[i] : 0xFF;
        }

        m_mmcToAtom = STATUS_OK;
    }
    break;

    case COM_WE:
    {
        WORD start = (WORD)m_globalData[2];
        WORD end = start + (WORD)m_globalData[3];

        WORD i, n = 4;
        for (i = start; i < end; ++i, ++n)
        {
            if (i < EESIZE)
            {
                m_eeprom[i] = m_globalData[n];
            }
        }
        SaveEE();

        m_mmcToAtom = STATUS_OK;
    }
    break;

    default:
        m_mmcToAtom = STATUS_COMPLETE | ERROR_NO_DATA;
        break;
    }
}

void CAtomMC::GetFileInfoSpecial(FILINFO *fno)
{
    if (fno == nullptr)
        return;

    if (m_pOpenfile != nullptr)
    {
        fno->fsize = f_size(m_pOpenfile);
        fno->fdate = 0;
        fno->ftime = 0;
        fno->fattrib = AM_ARC;
    }
}

uint8_t CAtomMC::fileOpen(uint8_t mode)
{
    int ret = 0;
    if (m_pEmulator != nullptr)
    {
        CString fullPath = GetFullPath((const char *)m_globalData);

        if (m_fileNum == 0)
        {
            ret = f_open(&fildata[0], fullPath, mode);
            if (ret == FR_OK)
            {
                m_pOpenfile = &fildata[0];
            }
        }
        else
        {
            m_fileNum = 0;
            if (!fildata[1].obj.fs)
                m_fileNum = 1;
            else if (!fildata[2].obj.fs)
                m_fileNum = 2;
            else if (!fildata[3].obj.fs)
                m_fileNum = 3;

            if (m_fileNum > 0)
            {
                ret = f_open(&fildata[m_fileNum], fullPath, mode);
                if (ret == FR_OK)
                {
                    m_pOpenfile = &fildata[m_fileNum];
                    ret = FILENUM_OFFSET | m_fileNum;
                }
                else
                {
                    m_pOpenfile = nullptr;
                }
            }
            else
            {
                ret = ERROR_TOO_MANY_OPEN;
            }
        }
    }
    return STATUS_COMPLETE | ret;
}

// ---------------------------------------------------------------------------
// SDDOS Stubs
// ---------------------------------------------------------------------------
void CAtomMC::WfnOpenSDDOSImg() { m_mmcToAtom = STATUS_OK; }
void CAtomMC::WfnReadSDDOSSect() { m_mmcToAtom = STATUS_OK; }
void CAtomMC::WfnWriteSDDOSSect() { m_mmcToAtom = STATUS_OK; }
void CAtomMC::WfnValidateSDDOSDrives() { m_mmcToAtom = STATUS_OK; }
void CAtomMC::WfnSerialiseSDDOSDrives() { m_mmcToAtom = STATUS_OK; }
void CAtomMC::WfnUnmountSDDOSImg() { m_mmcToAtom = STATUS_OK; }
void CAtomMC::WfnGetSDDOSImgNames() { m_mmcToAtom = STATUS_OK; }