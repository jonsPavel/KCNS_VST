$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Speech
$s=New-Object System.Speech.Synthesis.SpeechSynthesizer
try {
  $s.SelectVoice("Microsoft Zira Desktop")
  $s.SetOutputToWaveFile((Join-Path $PSScriptRoot 'phrase.wav'))
  $s.Speak('She whispers softly as the last snow settles. The city falls asleep. A single window still shines across the street.')
} finally {$s.Dispose()}