#ifndef _kernel_h
#define _kernel_h

#include <lib/actled.h>
#include <circle/koptions.h>
#include <circle/devicenameservice.h>
#include <circle/screen.h>
#include <circle/serial.h>
#include <circle/exceptionhandler.h>
#include <circle/interrupt.h>
#include <circle/timer.h>
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/usb/usbhcidevice.h>
#include <SDCard/emmc.h>
#include <fatfs/ff.h>
#include <wlan/bcm4343.h>
#include <wlan/hostap/wpa_supplicant/wpasupplicant.h>
#include <circle/net/netsubsystem.h>
#include <circle/types.h>
#include <circle/fs/fat/fatfs.h>
#include "atom_audio.h"
// #include <circle/synchronization.h> // Voor vertraging

#include "atom.h"

enum TShutdownMode
{
    ShutdownNone,
    ShutdownReboot,
    ShutdownHalt
};

class CKernel
{
public:
    CKernel(void);
    ~CKernel(void);

    boolean Initialize(void);
    TShutdownMode Run(void);
    unsigned GetDisplayWidth(void) const { return m_nWidth; }
    unsigned GetDisplayHeight(void) const { return m_nHeight; }

    static CKernel *Get(void) { return s_pThis; }
    CFATFileSystem *GetFileSystem(void) { return &m_FileSystem; }
    CAtomSpeakerAudio *GetSpeakerAudio(void) { return &m_SpeakerAudio; }
    unsigned GetCurrentCore(void) { return CMultiCoreSupport::ThisCore(); }
    CAtomEmulator *GetEmulator(unsigned nCore) { return m_AtomRunner.GetEmulator(nCore); }
    CTextConsole *GetConsole(void) { return m_AtomRunner.GetConsole(); }
    u8 GetWifiStatus(void) const
    {
        return m_nWifiStatus; // of m_bWifiConnected ? 0 : 1;
    }

private:
    CActLED m_ActLED;
    CKernelOptions m_Options;
    CDeviceNameService m_DeviceNameService;
    CBcmFrameBuffer m_FrameBuffer;
    CSerialDevice m_Serial;
    CInterruptSystem m_Interrupt;
    CAtomSpeakerAudio m_SpeakerAudio;
    CTimer m_Timer;
    CLogger m_Logger;
    CScheduler m_Scheduler; // <-- Toevoegen vóór apparaten/netwerk
    CEMMCDevice m_EMMC;
    CFATFileSystem m_FileSystem;
    CUSBHCIDevice m_USBHCI;
    CScreenDevice m_Screen;
    CBcm4343Device m_WLAN;
    CNetSubSystem m_Net;
    CWPASupplicant m_WPASupplicant;

    CAtomRunner m_AtomRunner;
    // Member variabele voor de status

    uint8_t m_nWifiStatus;
    unsigned m_nWidth;
    unsigned m_nHeight;
    static CKernel *s_pThis;
    boolean m_bJumperPresent;
};

#endif