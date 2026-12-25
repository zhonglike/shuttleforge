# Seven-conditions #1/#2 platform verification (Windows leg).
# WRITE-ONLY this increment: owner VM paused for +2 CPU upgrade,
# VM use forbidden until owner confirms recovery. When VM returns:
# foreground wt.exe host, single serial run, load snapshot before/
# after, window auto-close after logs captured, record VM config
# change (4->6 cores) and do NOT mix-compare with 4-core baseline.
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
# Portable CPython subset path is provisioned on VM (see M8/M9
# validation reports); adjust $Py if bundle location changes.
$Py = "C:\Users\zhong\weftforge-m8-validation\python-embed\python.exe"
& $Py ..\m8_sky_prototype\test_sky_prototype.py
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $Py ..\m8_ocean_atmosphere_prototype\test_ocean_atmosphere.py
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $Py test_m8_integration_prep.py
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $Py test_m8_candidate_prep.py
exit $LASTEXITCODE
