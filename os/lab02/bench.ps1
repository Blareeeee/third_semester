$ErrorActionPreference = 'Stop'
$rows = foreach ($n in 1000000,100000000) {
    foreach ($p in 1,2,3,4,6,8,12,48,128,1024) {
        foreach ($run in 0..5) {
            $lines = & "$PSScriptRoot/mc.exe" 5 $n -t $p
            if ($LASTEXITCODE -ne 0) { throw "Run failed for $n $p" }
            if ($run -eq 0) { continue }
            [pscustomobject]@{
                samples = $n
                threads = $p
                run = $run
                hits = ($lines[0] -split ' ')[1].Substring(5)
                seq_ms = ($lines[0] -split 'ms=')[1]
                par_ms = ($lines[1] -split 'ms=')[1]
            }
        }
    }
}
$rows | Export-Csv "$PSScriptRoot/results.csv" -NoTypeInformation -Encoding ascii
