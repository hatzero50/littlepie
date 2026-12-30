param(
    [string]$Port = 'COM3',
    [string]$Directory = (Join-Path $PSScriptRoot '../BearPiOut/live81'),
    [int]$Minutes = 55
)
$ErrorActionPreference = 'Stop'
$folder = [IO.Directory]::CreateDirectory($Directory).FullName
$path = Join-Path $folder ('board81-' + (Get-Date -Format yyyyMMdd-HHmmss-fff) + '.log')
$until = (Get-Date).AddMinutes($Minutes)
$started = $false
$tail = ''
$last = ''
Write-Output "Logging to $path"
while ((Get-Date) -lt $until) {
    $serial = [IO.Ports.SerialPort]::new($Port,115200,'None',8,'One')
    try {
        try { $serial.Open() }
        catch {
            if ($last -ne $_.Exception.Message) {
                $last = $_.Exception.Message
                Write-Warning $last
            }
            Start-Sleep -Seconds 1
            continue
        }
        $last = ''
        Write-Output "Listening on $Port"
        while ((Get-Date) -lt $until) {
            Start-Sleep -Milliseconds 100
            try { $data = $serial.ReadExisting() }
            catch {
                [IO.File]::AppendAllText($path,"`nCAPTURE81 disconnected`n")
                Write-Warning 'Serial disconnected, retrying'
                $tail = ''
                break
            }
            if (!$data) { continue }
            [IO.File]::AppendAllText($path,$data)
            $lines = ($tail + $data) -split "`n"
            $tail = $lines[-1]
            for ($i=0; $i -lt $lines.Length-1; $i++) {
                $line = $lines[$i].Trim()
                if ($line -match 'STUDIO81 (SUITE|SOAK|SNAP|END|keypad|BUS|recovered)') {
                    Write-Output $line
                }
                if ($line -match 'STUDIO81 SUITE start ') { $started = $true }
                elseif ($started -and $line -match 'STUDIO81 SUITE \w+ pass=') { return }
            }
        }
    } finally { $serial.Dispose() }
}
throw "Capture timed out. See $path"
