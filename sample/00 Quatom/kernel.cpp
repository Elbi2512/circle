#include "kernel.h"
#include <circle/memory.h>
#include <circle/string.h>
#include <circle/koptions.h>
#include <circle/time.h>
#include <circle/devicenameservice.h>
#include <circle/net/ntpdaemon.h>
#include <circle/gpiopin.h>
#include <circle/bcm2835.h>
#include <circle/memio.h>

#define DRIVE "SD:"
#define FIRMWARE_PATH DRIVE "/firmware/"
#define CONFIG_FILE DRIVE "/wpa_supplicant.conf"

static const char FromKernel[] = "kernel";

void Setup1MHzHardwareClock(void)
{
    // 1. Configureer GPIO 4 als GPCLK0 (ALT0)
    CGPIOPin clkPin(4, GPIOModeAlternateFunction0);

    // 2. Stop GPCLK0 en wacht tot de generator niet meer bezig is
    write32(ARM_CM_GP0CTL, ARM_CM_PASSWD | (1 << 5)); // KILL bit
    while (read32(ARM_CM_GP0CTL) & (1 << 7))
    {
    } // Wacht op BUSY bit

    // 3. Stel deler in: 19.2 MHz oscillator delen door 19.2 = 1.000 MHz
    // Integer divider = 19 (0x13), Fractioneel = 0.2 * 4096 = 819 (0x333)
    write32(ARM_CM_GP0DIV, ARM_CM_PASSWD | (19 << 12) | 819);

    // 4. Start GPCLK0 met de 19.2 MHz oscillator (SRC = 1) en MASH = 1 (voor fractionele middeling)
    // of gebruik een zuivere integer deler als je klokbron anders is geconfigureerd.
    write32(ARM_CM_GP0CTL, ARM_CM_PASSWD | (1 << 9) | (1 << 4) | 1);
}

CKernel *CKernel::s_pThis = nullptr;

CKernel::CKernel(void)
    : m_FrameBuffer(1366, 768, 32),
      m_Serial(&m_Interrupt),
      m_SpeakerAudio(&m_Interrupt),
      m_Timer(&m_Interrupt),
      m_Logger(m_Options.GetLogLevel(), &m_Timer),
      m_EMMC(&m_Interrupt, &m_Timer, &m_ActLED),
      m_USBHCI(&m_Interrupt, &m_Timer, TRUE),
      m_Screen(0, 0), // <-- Voeg deze regel toe
      m_WLAN(FIRMWARE_PATH),
      m_Net(0, 0, 0, 0, DEFAULT_HOSTNAME, NetDeviceTypeWLAN),
      m_WPASupplicant(CONFIG_FILE),
      m_AtomRunner(&m_FrameBuffer, &m_Timer, &m_DeviceNameService, CMemorySystem::Get()),
      m_nWifiStatus(0),
      m_nWidth(1360),
      m_nHeight(768),
      m_bJumperPresent(FALSE)
{
    s_pThis = this;
    m_AtomRunner.SetKernel(this);
    m_ActLED.Blink(5);
}

CKernel::~CKernel(void)
{
    s_pThis = nullptr;
}

boolean CKernel::Initialize(void)
{
    boolean bOK = TRUE;

    // 1. Hardware, Interrupts, Serial & Logger
    if (bOK)
        bOK = m_Interrupt.Initialize();
    if (bOK)
        bOK = m_Timer.Initialize();
    // if (bOK)
    //     Setup1MHzHardwareClock(); // 1 MHz hardware clock// change of plan: niet doen
    if (bOK)
        bOK = m_Serial.Initialize(115200);
    if (bOK)
        bOK = m_Logger.Initialize(&m_Serial);

    if (bOK)
    {
        if (!m_SpeakerAudio.Initialize())
        {
            m_Logger.Write(FromKernel, LogError, "Atom-speaker eventbuffers konden niet worden aangemaakt");
        }
    }

    // 2. Beeldscherm & EMMC Storage
    if (bOK)
    {
        bOK = m_FrameBuffer.Initialize();
        if (bOK)
        {
            m_nWidth = 1360; // m_FrameBuffer.GetWidth();
            m_nHeight = 768; // m_FrameBuffer.GetHeight();
            m_Logger.Write(
                FromKernel,
                LogNotice,
                "Display resolution: %u x %u",
                m_nWidth,
                m_nHeight);
        }
    }
    if (bOK)
        bOK = m_EMMC.Initialize();

    // 3. SD Kaart Mounten via FatFs
    if (bOK)
    {
        static FATFS fatfs;
        FRESULT res = f_mount(&fatfs, DRIVE, 1);
        bOK = (res == FR_OK);
        if (!bOK)
        {
            m_Logger.Write(FromKernel, LogError, "Kan SD-kaart niet mounten op %s (FRESULT=%d)!", DRIVE, res);
        }
    }
    // #ifndef USE_HW_GPIO
    // 4. USB Host Controller
    if (bOK)
    {
        bOK = m_USBHCI.Initialize();
    }
    // #endif

    FILINFO fno;
    if (f_stat(CONFIG_FILE, &fno) == FR_OK) // DRIVE verwijderd!
    {
        m_Logger.Write(FromKernel, LogNotice, "wifi config file found");
        m_bJumperPresent = FALSE; // FALSE betekent: geen jumper / wel Wi-Fi starten
        bOK = m_WLAN.Initialize();
        if (bOK)
            bOK = m_Net.Initialize(FALSE);
        if (bOK)
            bOK = m_WPASupplicant.Initialize();
    }
    else
    {
        m_Logger.Write(FromKernel, LogNotice, "wifi config file not found");
        m_bJumperPresent = TRUE; // Negeer Wi-Fi in Run()
    }

    // 7. Initialiseer Atom Runner direct zodat USB Keyboard hooks op tijd geregistreerd zijn!
    if (bOK)
    {
        bOK = m_AtomRunner.Initialize();
    }

    return bOK;
}

TShutdownMode CKernel::Run(void)
{
    m_Logger.Write(FromKernel, LogNotice, "Compile time: " __DATE__ " " __TIME__);

    if (!m_bJumperPresent)
    {
        m_Logger.Write(FromKernel, LogNotice, "Wachten op Wi-Fi en IP-adres via DHCP...");
        m_nWifiStatus = 1;
        unsigned nRetries = 0;
        while (!m_Net.IsRunning())
        {
            m_Scheduler.MsSleep(100);
            nRetries++;

            if (nRetries % 20 == 0)
            {
                m_Logger.Write(FromKernel, LogNotice, "Wachten op verbinding... (%u sec)", nRetries / 10);
                m_WLAN.DumpStatus();
            }

            if (nRetries >= 300) // 30 seconden time-out
            {
                m_Logger.Write(FromKernel, LogWarning, "Wi-Fi time-out bereikt. Doorgaan...");
                break;
            }
        }

        if (m_Net.IsRunning())
        {
            CString IPString;
            m_Net.GetConfig()->GetIPAddress()->Format(&IPString);
            m_Logger.Write(FromKernel, LogNotice, "Wi-Fi verbonden! IP-adres: %s", (const char *)IPString);
            m_nWifiStatus = 0;
            m_Timer.SetTimeZone(120); // CEST (+2)
            m_Logger.Write(FromKernel, LogNotice, "Tijd synchroniseren via NTP (pool.ntp.org)...");
            new CNTPDaemon("nl.pool.ntp.org", &m_Net);

            for (unsigned nNtpWait = 0; nNtpWait < 50; nNtpWait++)
            {
                m_Scheduler.MsSleep(100);
                if (m_Timer.GetTime() > 100000)
                {
                    m_Logger.Write(FromKernel, LogNotice, "NTP tijd succesvoll gesynchroniseerd!");
                    break;
                }
            }
        }
    }

    // Start multi-core emulatie (Core 0 handelt emulator 0 + USB I/O af)
    m_Logger.Write(FromKernel, LogNotice, "Start AtomRunner...");
    m_AtomRunner.Run(0);

    return ShutdownHalt;
}