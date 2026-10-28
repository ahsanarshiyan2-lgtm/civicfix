$edge = "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
$profile = "d:\project 0.1\build\edge_profile"

$targets = @(
  @{ w = 1440; h = 3600; out = "d:\project 0.1\docs\screenshots\home_1440.png"; url = "http://localhost:8080/" },
  @{ w = 768;  h = 4600; out = "d:\project 0.1\docs\screenshots\home_768.png";  url = "http://localhost:8080/" },
  @{ w = 360;  h = 5600; out = "d:\project 0.1\docs\screenshots\home_360.png";  url = "http://localhost:8080/" },
  @{ w = 1440; h = 1200; out = "d:\project 0.1\docs\screenshots\login_1440.png"; url = "http://localhost:8080/login.html" },
  @{ w = 360;  h = 1200; out = "d:\project 0.1\docs\screenshots\login_360.png";  url = "http://localhost:8080/login.html" },
  @{ w = 1440; h = 1300; out = "d:\project 0.1\docs\screenshots\register_1440.png"; url = "http://localhost:8080/register.html" },
  @{ w = 360;  h = 1300; out = "d:\project 0.1\docs\screenshots\register_360.png";  url = "http://localhost:8080/register.html" }
)

foreach ($t in $targets) {
  Write-Host "Capturing $($t.out)..."
  $argList = @(
    "--headless=new",
    "--disable-gpu",
    "--disable-extensions",
    "--no-first-run",
    "--virtual-time-budget=4000",
    "--user-data-dir=$profile",
    "--window-size=$($t.w),$($t.h)",
    "--screenshot=$($t.out)",
    $t.url
  )
  $p = Start-Process -FilePath $edge -ArgumentList $argList -Wait -PassThru
}
Write-Host "Done!"
