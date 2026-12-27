# Requires a development FFmpeg with lavfi. The app tests use the bundled encoder.
$ErrorActionPreference = 'Stop'
$root = Join-Path $PSScriptRoot '..\build'
$folder = New-Item -ItemType Directory -Force -Path (Join-Path $root ('cinema-inputs-' + [guid]::NewGuid().ToString('N')))
Push-Location $folder.FullName
try {
    function New-CinemaFixture {
        & ffmpeg.exe -v error -n @args
        if ($LASTEXITCODE) {throw 'FFmpeg fixture generation failed'}
    }
    New-CinemaFixture -f lavfi -i "testsrc2=s=320x240:r=25:d=6" -f lavfi -i "sine=frequency=600:duration=6" -vcodec libx264 -acodec aac "movie ä.mp4"
    New-CinemaFixture -i "movie ä.mp4" -an -vf transpose=1 silent.mp4
    New-CinemaFixture -f lavfi -i "color=black:s=320x240:r=30:d=6,drawbox=color=red:t=fill:enable='between(t,0.5,1.49)',drawbox=color=green:t=fill:enable='between(t,2.5,3.49)',drawbox=color=blue:t=fill:enable='between(t,4.5,5.49)'" -f lavfi -i "aevalsrc=sin(2*PI*(200+100*floor(t+0.5))*t)*0.1:d=6:s=48000" -vcodec libx264 -acodec aac timing.mp4
    New-CinemaFixture -f lavfi -i "gradients=s=1280x720:r=30:c0=0x284051:c1=0x03070e:type=radial:speed=0.01:d=8.4" -vcodec libx264 -preset ultrafast -pix_fmt yuv420p raven-source.mp4
    New-Item -ItemType Directory -Path sound221 | Out-Null
    New-CinemaFixture -i timing.mp4 -af volume=16dB -t 1.2 -vn loud.wav
    New-CinemaFixture -i silent.mp4 -vframes 1 raw.bmp
    New-CinemaFixture -ss 1.4 -i "movie ä.mp4" -vframes 1 frame.png
    $json='{"source":{"relative_file":"timing.mp4"},"transcription":{"duration_seconds":3,"segments":[{"start":0.1,"end":2.5,"text":"Klanggeist"}]}}'
    [IO.File]::WriteAllText((Join-Path $folder.FullName 'demo.lyrics.json'),$json)
    Write-Output $folder.FullName
} finally {
    Pop-Location
}
