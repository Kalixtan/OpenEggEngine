/*
    _____               __  ___          __            ____        _      __
   / ___/__ ___ _  ___ /  |/  /__  ___  / /_____ __ __/ __/_______(_)__  / /_
  / (_ / _ `/  ' \/ -_) /|_/ / _ \/ _ \/  '_/ -_) // /\ \/ __/ __/ / _ \/ __/
  \___/\_,_/_/_/_/\__/_/  /_/\___/_//_/_/\_\\__/\_, /___/\__/_/ /_/ .__/\__/
                                               /___/             /_/
                                             
  See Copyright Notice in gmMachine.h

*/

#include "gmConfig.h"
#include "gmLog.h"
#include "gmMem.h"

gmLog::gmLog() :
  m_mem(1, GMLOG_CHAINSIZE)
{
  m_first = NULL;
  m_last = NULL;
  m_curr = NULL;

  m_memApproxLimit = -1;
}



gmLog::~gmLog()
{
}



void gmLog::Reset()
{
  m_deferred.clear();
  ++m_generation;
  m_first = NULL;
  m_last = NULL;
  m_curr = NULL;
  m_mem.Reset();
}



void gmLog::ResetAndFreeMemory()
{
  m_deferred.clear();
  ++m_generation;
  m_first = NULL;
  m_last = NULL;
  m_curr = NULL;
  m_mem.ResetAndFreeMemory();
}



void GM_CDECL gmLog::LogEntry(const char * a_format, ...)
{
  va_list ap;
  char buffer[GMLOG_CHAINSIZE];

  va_start(ap, a_format);
	_gmvsnprintf(buffer, GMLOG_CHAINSIZE, a_format, ap);
	va_end(ap);
  strcat(buffer, GM_NL);

  if( (m_memApproxLimit > 0) && (m_mem.GetSystemMemUsed() > (unsigned int)m_memApproxLimit) )
  {
    m_mem.Reset();
  }

  // add to entry list
  Entry * entry = (Entry *) m_mem.AllocBytes(sizeof(Entry) + sizeof(int), GM_DEFAULT_ALLOC_ALIGNMENT);
  if(entry != NULL)
  {
    char * text = (char *) m_mem.AllocBytes( (int)strlen(buffer) + 1, GM_DEFAULT_ALLOC_ALIGNMENT);
    if(text)
    {
      strcpy(text, buffer);
      entry->m_text = text;
      entry->m_next = NULL;
      entry->m_sourceLine = -1;
      entry->m_runtimeSource = false;
      if(m_last)
      {
        m_last->m_next = entry;
        m_last = entry;
      }
      else
      {
        m_first = m_last = entry;
      }
    }
  }
}

void GM_CDECL gmLog::LogDeferredEntry(const char * a_format, ...)
{
  char buffer[GMLOG_CHAINSIZE];
  va_list args;
  va_start(args, a_format);
  _gmvsnprintf(buffer, sizeof(buffer), a_format, args);
  va_end(args);
  buffer[sizeof(buffer) - sizeof(GM_NL)] = '\0';
  m_deferred.emplace_back(buffer);
}

void gmLog::FlushDeferred()
{
  for(const std::string& message : m_deferred) LogEntry("%s", message.c_str());
  m_deferred.clear();
}

void gmLog::LogSourceError(int a_line, const char * a_message)
{
  Entry * previous = m_last;
  LogEntry("error (%d) %s", a_line, a_message);
  if(m_last && m_last != previous) m_last->m_sourceLine = a_line;
}

const char * gmLog::GetEntry(bool &a_first, int * a_sourceLine, bool * a_runtimeSource)
{
  if(a_first == true)
  {
    a_first = false;
    m_curr = m_first;
  }

  if(m_curr)
  {
    const char * text = m_curr->m_text;
    if(a_sourceLine) *a_sourceLine = m_curr->m_sourceLine;
    if(a_runtimeSource) *a_runtimeSource = m_curr->m_runtimeSource;
    m_curr = m_curr->m_next;
    return text;
  }

  return NULL;
}

const char * gmLog::GetEntryAfter(const Marker& marker, bool &a_first, bool * a_runtimeSource)
{
  if(a_first)
  {
    a_first = false;
    m_curr = marker.generation == m_generation && marker.tail
      ? static_cast<Entry *>(marker.tail)->m_next : m_first;
  }
  if(!m_curr) return NULL;
  const char * text = m_curr->m_text;
  if(a_runtimeSource) *a_runtimeSource = m_curr->m_runtimeSource;
  m_curr = m_curr->m_next;
  return text;
}

void gmLog::DiscardAfter(const Marker& marker)
{
  if(marker.generation != m_generation || !marker.tail) { Reset(); return; }
  m_last = static_cast<Entry *>(marker.tail);
  m_last->m_next = NULL;
  m_curr = NULL;
}

bool gmLog::RemoveTrailingBlank()
{
  if(!m_last || strcmp(m_last->m_text, GM_NL) != 0) return false;
  Entry * previous = NULL;
  for(Entry * entry = m_first; entry && entry != m_last; entry = entry->m_next)
    previous = entry;
  if(previous) previous->m_next = NULL;
  else m_first = NULL;
  m_last = previous;
  m_curr = NULL;
  return true;
}


void gmLog::SetMemLimit(int a_limit)
{
  m_memApproxLimit = a_limit;
}

