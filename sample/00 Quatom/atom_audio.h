#pragma once

#include <stdint.h>
#include <circle/sound/hdmisoundbasedevice.h>

class CAtomSpeakerAudio : public CHDMISoundBaseDevice
{
public:
  static constexpr unsigned SampleRate = 48000;

  explicit CAtomSpeakerAudio(CInterruptSystem *pInterrupt);
  ~CAtomSpeakerAudio();

  bool Initialize();
  bool IsInitialized() const { return m_bInitialized; }
  void ResetStream();
  void SetTimeBase(unsigned core, u64 timeNs);
  void SetActiveCore(unsigned core);
  bool RecordTransition(unsigned core, u64 timeNs, bool state);
  boolean Start() override;

protected:
  unsigned GetChunk(s16 *pBuffer, unsigned nChunkSize) override;

private:
  static constexpr unsigned CoreCount = 4;
  static constexpr unsigned EventCapacity = 32768;
  static constexpr unsigned EventMask = EventCapacity - 1;
  static constexpr u64 AudioDelayNs = 20000000;

  struct TSpeakerEvent
  {
    u64 timeNs;
    bool state;
  };

  struct TEventQueue
  {
    TSpeakerEvent *pEvents;
    volatile unsigned nHead;
    volatile unsigned nTail;
  };

  bool PopEvent(unsigned core, TSpeakerEvent *pEvent);
  void UpdateVoice(unsigned core, u64 targetTimeNs);

  TEventQueue m_Queues[CoreCount];
  TSpeakerEvent m_NextEvent[CoreCount];
  bool m_bHasNextEvent[CoreCount];
  bool m_bSpeakerState[CoreCount];
  bool m_bVoiceStarted[CoreCount];
  bool m_bInitialized;
  volatile unsigned m_nActiveCore;
  volatile u64 m_TimeBaseNs[CoreCount];
  u64 m_SampleTimeNs;
  unsigned m_nSampleRemainder;
  int32_t m_nPreviousInput;
  int32_t m_nFilteredOutput;
};
