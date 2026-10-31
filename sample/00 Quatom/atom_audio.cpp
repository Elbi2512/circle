#include "atom_audio.h"

#include <string.h>

CAtomSpeakerAudio::CAtomSpeakerAudio(CInterruptSystem *pInterrupt)
    : CHDMISoundBaseDevice(pInterrupt, SampleRate, 384),
    m_bInitialized(false),
    m_nActiveCore(0),
    m_SampleTimeNs(0),
      m_nSampleRemainder(0),
      m_nPreviousInput(0),
      m_nFilteredOutput(0)
{
  SetWriteFormat(SoundFormatSigned16, 2);

  for (unsigned core = 0; core < CoreCount; ++core)
  {
    m_Queues[core].pEvents = nullptr;
    m_Queues[core].nHead = 0;
    m_Queues[core].nTail = 0;
    m_bHasNextEvent[core] = false;
    m_bSpeakerState[core] = false;
    m_bVoiceStarted[core] = false;
    m_TimeBaseNs[core] = 0;
  }
}

CAtomSpeakerAudio::~CAtomSpeakerAudio()
{
  for (unsigned core = 0; core < CoreCount; ++core)
  {
    delete[] m_Queues[core].pEvents;
    m_Queues[core].pEvents = nullptr;
  }
}

bool CAtomSpeakerAudio::Initialize()
{
  if (m_bInitialized)
  {
    return true;
  }

  for (unsigned core = 0; core < CoreCount; ++core)
  {
    m_Queues[core].pEvents = new TSpeakerEvent[EventCapacity];
    if (m_Queues[core].pEvents == nullptr)
    {
      for (unsigned allocated = 0; allocated < core; ++allocated)
      {
        delete[] m_Queues[allocated].pEvents;
        m_Queues[allocated].pEvents = nullptr;
      }

      return false;
    }
  }

  ResetStream();
  m_bInitialized = true;
  return true;
}

boolean CAtomSpeakerAudio::Start()
{
  if (!m_bInitialized)
  {
    return FALSE;
  }

  ResetStream();
  return CHDMISoundBaseDevice::Start();
}

void CAtomSpeakerAudio::ResetStream()
{
  for (unsigned core = 0; core < CoreCount; ++core)
  {
    m_Queues[core].nHead = 0;
    m_Queues[core].nTail = 0;
    m_bHasNextEvent[core] = false;
    m_bSpeakerState[core] = false;
    m_bVoiceStarted[core] = false;
  }

  m_SampleTimeNs = 0;
  m_nSampleRemainder = 0;
  m_nPreviousInput = 0;
  m_nFilteredOutput = 0;
}

void CAtomSpeakerAudio::SetTimeBase(unsigned core, u64 timeNs)
{
  if (core < CoreCount)
  {
    __atomic_store_n(&m_TimeBaseNs[core], timeNs, __ATOMIC_RELEASE);
  }
}

void CAtomSpeakerAudio::SetActiveCore(unsigned core)
{
  if (core < CoreCount)
  {
    __atomic_store_n(&m_nActiveCore, core, __ATOMIC_RELEASE);
  }
}

bool CAtomSpeakerAudio::RecordTransition(unsigned core, u64 timeNs, bool state)
{
  if (core >= CoreCount)
  {
    return false;
  }

  if (!IsActive())
  {
    return true;
  }

  const u64 timeBaseNs = __atomic_load_n(&m_TimeBaseNs[core], __ATOMIC_ACQUIRE);
  if (timeNs < timeBaseNs)
  {
    return true;
  }
  timeNs -= timeBaseNs;

  TEventQueue &queue = m_Queues[core];
  if (queue.pEvents == nullptr)
  {
    return false;
  }

  const unsigned head = __atomic_load_n(&queue.nHead, __ATOMIC_RELAXED);
  const unsigned nextHead = (head + 1) & EventMask;
  const unsigned tail = __atomic_load_n(&queue.nTail, __ATOMIC_ACQUIRE);
  if (nextHead == tail)
  {
    return false;
  }

  queue.pEvents[head].timeNs = timeNs;
  queue.pEvents[head].state = state;
  __atomic_store_n(&queue.nHead, nextHead, __ATOMIC_RELEASE);
  return true;
}

bool CAtomSpeakerAudio::PopEvent(unsigned core, TSpeakerEvent *pEvent)
{
  TEventQueue &queue = m_Queues[core];
  const unsigned tail = __atomic_load_n(&queue.nTail, __ATOMIC_RELAXED);
  const unsigned head = __atomic_load_n(&queue.nHead, __ATOMIC_ACQUIRE);
  if (tail == head)
  {
    return false;
  }

  *pEvent = queue.pEvents[tail];
  __atomic_store_n(&queue.nTail, (tail + 1) & EventMask, __ATOMIC_RELEASE);
  return true;
}

void CAtomSpeakerAudio::UpdateVoice(unsigned core, u64 targetTimeNs)
{
  while (true)
  {
    if (!m_bHasNextEvent[core])
    {
      m_bHasNextEvent[core] = PopEvent(core, &m_NextEvent[core]);
      if (!m_bHasNextEvent[core])
      {
        return;
      }
    }

    if (m_NextEvent[core].timeNs > targetTimeNs)
    {
      return;
    }

    m_bSpeakerState[core] = m_NextEvent[core].state;
    m_bVoiceStarted[core] = true;
    m_bHasNextEvent[core] = false;
  }
}

unsigned CAtomSpeakerAudio::GetChunk(s16 *pBuffer, unsigned nChunkSize)
{
  for (unsigned sample = 0; sample + 1 < nChunkSize; sample += 2)
  {
    const bool targetTimeAvailable = m_SampleTimeNs >= AudioDelayNs;
    if (targetTimeAvailable)
    {
      const u64 targetTimeNs = m_SampleTimeNs - AudioDelayNs;
      for (unsigned core = 0; core < CoreCount; ++core)
      {
        UpdateVoice(core, targetTimeNs);
      }
    }

    int32_t input = 0;
    if (targetTimeAvailable)
    {
      const unsigned activeCore = __atomic_load_n(&m_nActiveCore, __ATOMIC_ACQUIRE);
      if (m_bVoiceStarted[activeCore])
      {
        input = m_bSpeakerState[activeCore] ? 4000 : -4000;
      }
    }

    m_nFilteredOutput = input - m_nPreviousInput + (m_nFilteredOutput * 32604) / 32768;
    m_nPreviousInput = input;

    int32_t output = m_nFilteredOutput;
    if (output > 16000)
    {
      output = 16000;
    }
    else if (output < -16000)
    {
      output = -16000;
    }

    pBuffer[sample] = static_cast<s16>(output);
    pBuffer[sample + 1] = static_cast<s16>(output);

    m_SampleTimeNs += 1000000000ULL / SampleRate;
    m_nSampleRemainder += 1000000000U % SampleRate;
    if (m_nSampleRemainder >= SampleRate)
    {
      ++m_SampleTimeNs;
      m_nSampleRemainder -= SampleRate;
    }
  }

  return nChunkSize - (nChunkSize & 1);
}
