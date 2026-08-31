# One-shot training setup + end-to-end smoke test.
# Reuses an existing torch install (conda base, default python, ...) when found;
# otherwise creates a local .venv and installs CUDA torch.
# Run from PowerShell:
#   powershell -ExecutionPolicy Bypass -File training\setup.ps1
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

$candidates = @("python")
if (Get-Command conda -ErrorAction SilentlyContinue) {
    $base = (conda info --base 2>$null | Select-Object -First 1)
    if ($base) { $candidates += (Join-Path $base "python.exe") }
}

$py = $null
foreach ($c in $candidates) {
    & $c -c "import torch" 2>$null | Out-Null
    if ($LASTEXITCODE -eq 0) { $py = $c; break }
}

if (-not $py) {
    Write-Host "No existing torch found; creating .venv and installing CUDA torch (~2.5 GB)..."
    python -m venv .venv
    $py = Join-Path $PSScriptRoot ".venv\Scripts\python.exe"
    & $py -m pip install --upgrade pip
    & $py -m pip install torch --index-url https://download.pytorch.org/whl/cu124
}

Write-Host "Using Python: $py"
& $py -m pip install numpy python-chess

Write-Host "== GPU check =="
& $py -c "import torch; print('torch', torch.__version__, '| cuda_available =', torch.cuda.is_available())"

Write-Host "== synthetic smoke test (train 1 epoch + export TorchScript) =="
& $py synthetic_pgn.py 200 random_games.pgn
& $py train.py --pgn random_games.pgn --channels 32 --blocks 2 --epochs 1 --out chessnet.pt
& $py export.py --checkpoint chessnet.pt --out chessnet_scripted.pt

Write-Host ""
Write-Host "ALL DONE. If you saw 'Saved TorchScript model' above, the pipeline works end-to-end."
