param([Parameter(Mandatory=$true)][string]$Out,[switch]$Smoke)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$outPath=[System.IO.Path]::GetFullPath($Out)
if(Test-Path -LiteralPath $outPath){throw "Output directory already exists: $outPath"}
New-Item -ItemType Directory -Path $outPath | Out-Null
$receipt=[ordered]@{result='HOLD';profile=$(if($Smoke){'smoke'}else{'full'});physical_claim='not adjudicated';gates=[ordered]@{};source='';tree='';exe_sha256='';host=@{};limitations=@{cache_residency='NOT_VERIFIED';hardware_counters='NOT_RUN';temperature='NOT_RUN';actual_non_avx2_hardware='NOT_RUN unless probe on such machine';affinity_policy='observe only; no affinity or power changes'}}
function Save-Receipt { $receipt | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $outPath 'receipt.json') -Encoding UTF8 }
function Gate([string]$Name,[string[]]$Arguments,[string]$Stdout){
    $receipt.gates[$Name]='NOT_RUN';Save-Receipt
    Write-Host "Running $Name"
    $err=Join-Path $outPath ($Name+'.stderr')
    # Retain a real .NET process handle; Start-Process -PassThru can lose ExitCode
    # for a fast child under Windows PowerShell 5.1.
    $info=[System.Diagnostics.ProcessStartInfo]::new()
    $info.FileName=Join-Path $root 'msh_physical.exe'
    $info.Arguments=$Arguments -join ' '
    $info.WorkingDirectory=$root
    $info.UseShellExecute=$false
    $info.CreateNoWindow=$true
    $info.RedirectStandardOutput=$true
    $info.RedirectStandardError=$true
    $proc=[System.Diagnostics.Process]::new()
    $proc.StartInfo=$info
    $stdoutStream=[System.IO.FileStream]::new((Join-Path $outPath $Stdout),[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::ReadWrite,1,$true)
    $stderrStream=[System.IO.FileStream]::new($err,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::ReadWrite,1,$true)
    try {
        if(-not $proc.Start()){throw "$Name could not start"}
        $stdoutTask=$proc.StandardOutput.BaseStream.CopyToAsync($stdoutStream)
        $stderrTask=$proc.StandardError.BaseStream.CopyToAsync($stderrStream)
        try {$receipt.host[$Name+'_process_affinity_mask']=$proc.ProcessorAffinity.ToInt64().ToString('X');Save-Receipt} catch {$receipt.host[$Name+'_process_affinity_mask']='NOT_RUN'}
        $last=''
        while(-not $proc.WaitForExit(1000)){
            $line=Get-Content -LiteralPath $err -Tail 1 -ErrorAction SilentlyContinue
            if($line -and $line -ne $last){Write-Host $line;$last=$line}
        }
        $proc.WaitForExit()
        $stdoutTask.GetAwaiter().GetResult()
        $stderrTask.GetAwaiter().GetResult()
        $rc=$proc.ExitCode
        if($null -eq $rc){throw "$Name exit code unavailable"}
    } finally {
        $stdoutStream.Dispose()
        $stderrStream.Dispose()
        $proc.Dispose()
    }
    $receipt.host[$Name+'_exit_code']=$rc
    if($rc -ne 0){$receipt.gates[$Name]='FAIL';Save-Receipt;Get-Content -LiteralPath $err -Tail 20;throw "$Name failed, exit $rc"}
    $receipt.gates[$Name]='PASS';Save-Receipt
}
try {
    $manifest=Get-Content -Raw -LiteralPath (Join-Path $root 'manifest.json') | ConvertFrom-Json
    foreach($f in $manifest.files){
        if([System.IO.Path]::IsPathRooted($f.path) -or $f.path -match '(^|/)\.\.(/|$)'){throw 'Unsafe manifest path'}
        $path=Join-Path $root $f.path
        if(!(Test-Path -LiteralPath $path -PathType Leaf)){throw "Missing $($f.path)"}
        if((Get-Item -LiteralPath $path).Length -ne $f.bytes -or (Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash.ToLowerInvariant() -ne $f.sha256){throw "Hash mismatch $($f.path)"}
    }
    $receipt.gates['package-manifest']='PASS'
    $receipt.source=$manifest.source;$receipt.tree=$manifest.tree
    $receipt.exe_sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $root 'msh_physical.exe')).Hash.ToLowerInvariant()
    $receipt.package_manifest_sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $root 'manifest.json')).Hash.ToLowerInvariant()
    $receipt.host.powershell=$PSVersionTable.PSVersion.ToString()
    $receipt.host.powershell_exe_sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath (Get-Process -Id $PID).Path).Hash.ToLowerInvariant()
    $receipt.host.os=[System.Environment]::OSVersion.VersionString
    $receipt.host.logical_cpus=[System.Environment]::ProcessorCount
    $receipt.host.launcher_affinity_mask=(Get-Process -Id $PID).ProcessorAffinity.ToInt64().ToString('X')
    $receipt.host.power_plan=((& powercfg /getactivescheme 2>&1) -join ' ')
    try {
        $receipt.host.cpu=@(Get-CimInstance Win32_Processor | Select-Object Name,Manufacturer,NumberOfCores,NumberOfLogicalProcessors,CurrentClockSpeed,MaxClockSpeed,L2CacheSize,L3CacheSize)
        $receipt.host.memory=@(Get-CimInstance Win32_PhysicalMemory | Select-Object Capacity,Speed,ConfiguredClockSpeed,DeviceLocator,BankLabel,Manufacturer,PartNumber)
        $receipt.host.os_detail=Get-CimInstance Win32_OperatingSystem | Select-Object Caption,Version,BuildNumber,TotalVisibleMemorySize,FreePhysicalMemory
    } catch {$receipt.host.cim_error=$_.Exception.Message}
    try {$receipt.host.cache_inventory=@(Get-CimInstance Win32_CacheMemory | Select-Object Purpose,Level,InstalledSize,MaxCacheSize,BlockSize)} catch {$receipt.host.cache_inventory='NOT_RUN'}
    $receipt.host.clock_note='CIM snapshot, not measured active frequency'
    Save-Receipt
    Copy-Item -LiteralPath (Join-Path $root 'manifest.json') -Destination $outPath
    Copy-Item -LiteralPath (Join-Path $root 'build-receipt.json') -Destination $outPath
    Gate 'probe' @('--probe') 'probe.txt'
    Gate 'correctness' @('--test') 'correctness.txt'
    $bench=@('--bench','--fixtures',('"{0}"' -f (Join-Path $root 'fixtures')))
    $spatial=@('--spatial');$components=@('--components')
    if($Smoke){$bench+= '--smoke';$spatial+= '--smoke';$components+= '--smoke'}
    Gate 'bench' $bench 'raw.csv'
    Gate 'spatial' $spatial 'spatial.csv'
    Gate 'components' $components 'components.csv'
    $receipt.result='PASS execution gates; HOLD physical interpretation'
    Save-Receipt
    Write-Host "Raw evidence: $outPath"
    exit 0
} catch {
    $receipt.error=$_.Exception.Message;Save-Receipt
    Write-Error $_
    exit 1
}
