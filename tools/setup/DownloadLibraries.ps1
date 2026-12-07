# DownloadLibraries.ps1
#
# What it does: downloads the libraries the course uses into the external
# folder, at exact pinned versions. Visual Studio runs it for you, through
# the Setup project, at the start of every build. The first build downloads
# everything (about 45 MB, usually under a minute). After that each library
# is already there, so the script finishes almost immediately.
#
# Why you are given it: keeping large third party files out of the
# repository keeps cloning quick, and downloading them by hand would be a
# chore that teaches nothing about graphics.
#
# When you might open it: probably never. If a download fails, the error in
# Visual Studio's Output window says which library and why.
#
# To change a library's version, change its line in $Libraries below and
# update maintainers/DEPENDENCIES.md to match. The next build downloads the new version.

param(
    # The repository's top folder. The Setup project passes it in.
    [Parameter(Mandatory = $true)][string]$Root
)

$ErrorActionPreference = 'Stop'

# Each library: the folder it goes in under external, the exact download,
# and, for prebuilt binaries, the SHA256 hash the download must match.
# Source code comes from GitHub archives pinned to an exact tag or commit.
# Skip lists top level folders of the download we never use. SPIRV-Cross's
# thousands of test shaders have very long names, which would break the
# 260 character path limit Windows has unless long paths are switched on.
$Libraries = @(
    @{ Name = 'SDL3';            Url = 'https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-devel-3.4.20-VC.zip';
       Sha256 = '1ec3009655ee37b1f73e52b3b120acc5afd8abaf9532f3303b1bf1dfe91b5969' }
    @{ Name = 'dxc';             Url = 'https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.9.2602/dxc_2026_02_20.zip';
       Sha256 = 'a1e89031421cf3c1fca6627766ab3020ca4f962ac7e2caa7fab2b33a8436151e' }
    @{ Name = 'SDL_shadercross'; Url = 'https://github.com/libsdl-org/SDL_shadercross/archive/1ff05bec573988a98ef9e0260b4da44f512b8367.zip' }
    @{ Name = 'SPIRV-Cross';     Url = 'https://github.com/KhronosGroup/SPIRV-Cross/archive/refs/tags/vulkan-sdk-1.4.350.1.zip';
       Skip = @('reference', 'shaders*', 'tests-other') }
    @{ Name = 'imgui';           Url = 'https://github.com/ocornut/imgui/archive/refs/tags/v1.93.0.zip' }
    @{ Name = 'glm';             Url = 'https://github.com/g-truc/glm/archive/refs/tags/1.0.3.zip' }
    @{ Name = 'stb';             Url = 'https://github.com/nothings/stb/archive/5c6ed623b9a65d7410639b8aa311f7ed0d9966e4.zip' }
)

# Windows refuses a path of 260 characters or more, and a folder path of
# 248 or more, unless long paths are switched on in the registry, which we
# never ask students to do.
$MaxFilePath = 259
$MaxFolderPath = 247

# Lines in this form appear in Visual Studio's Error List, not just the
# Output window.
function Write-BuildError([string]$Message)
{
    Write-Host "DownloadLibraries : error : $Message"
}

# A library is up to date when its folder holds a note of the exact URL it
# came from. A changed URL, or a download that never finished, means it is
# fetched again.
function Test-UpToDate([string]$Folder, [string]$Url)
{
    $note = Join-Path $Folder '.downloaded-from'
    return (Test-Path $note) -and ((Get-Content $note -Raw).Trim() -eq $Url)
}

# Works out a file's SHA256 hash with .NET directly. Get-FileHash would be
# simpler, but it is missing when Windows PowerShell is started from inside
# PowerShell 7, which happens on GitHub's build machines and on some
# students' computers.
function Get-Sha256([string]$Path)
{
    $sha = [System.Security.Cryptography.SHA256]::Create()
    $stream = [System.IO.File]::OpenRead($Path)
    try
    {
        $bytes = $sha.ComputeHash($stream)
    }
    finally
    {
        $stream.Dispose()
        $sha.Dispose()
    }
    return ([System.BitConverter]::ToString($bytes) -replace '-', '').ToLowerInvariant()
}

# The path inside the zip with its top folder removed. GitHub archives and
# the SDL zip put everything inside one top folder, such as imgui-1.93.0.
# Leaving it out keeps the path under external the same for every version,
# and keeps paths short.
function Get-InnerPath([string]$EntryName, [string]$TopFolder)
{
    if ($TopFolder -and $EntryName.StartsWith($TopFolder))
    {
        return $EntryName.Substring($TopFolder.Length)
    }
    return $EntryName
}

# The top folder every entry in the zip shares, such as 'imgui-1.93.0/', or
# an empty string if they do not all share one.
function Get-TopFolder($Entries)
{
    $first = $Entries[0].FullName
    $slash = $first.IndexOf('/')
    if ($slash -lt 0) { return '' }

    $top = $first.Substring(0, $slash + 1)
    foreach ($entry in $Entries)
    {
        if (-not $entry.FullName.StartsWith($top)) { return '' }
    }
    return $top
}

# True when the entry is inside a top level folder the library skips.
function Test-Skipped([string]$InnerPath, $Skip)
{
    $firstPart = $InnerPath.Split('/')[0]
    foreach ($pattern in $Skip)
    {
        if ($firstPart -like $pattern) { return $true }
    }
    return $false
}

# Stops with a clear message, before anything is unpacked, if a file would
# land on a path Windows cannot handle.
function Assert-PathFits([string]$Path)
{
    $parent = Split-Path $Path -Parent
    if ($Path.Length -gt $MaxFilePath -or $parent.Length -gt $MaxFolderPath)
    {
        throw "The path $Path is $($Path.Length) characters long, more than Windows allows. Move the project to a folder with a shorter path, such as C:\Users\<your name>\source\repos, and build again."
    }
}

# Unpacks the zip into Destination, one entry at a time, leaving out the
# top folder and any skipped folders. .NET's zip classes are many times
# faster than PowerShell's Expand-Archive.
function Expand-Library([string]$Zip, [string]$Destination, $Skip)
{
    $archive = [System.IO.Compression.ZipFile]::OpenRead($Zip)
    try
    {
        $entries = @($archive.Entries)
        $top = Get-TopFolder $entries

        # Work out every file's path first, so a path that is too long is
        # reported before anything is written.
        $files = @()
        foreach ($entry in $entries)
        {
            $inner = Get-InnerPath $entry.FullName $top
            # Folders are entries whose name ends in a slash. They are
            # created as the files inside them are written.
            if ($inner -eq '' -or $inner.EndsWith('/')) { continue }
            if (Test-Skipped $inner $Skip) { continue }

            $path = Join-Path $Destination ($inner -replace '/', '\')
            Assert-PathFits $path
            $files += @{ Entry = $entry; Path = $path }
        }

        foreach ($file in $files)
        {
            $parent = Split-Path $file.Path -Parent
            if (-not (Test-Path $parent)) { New-Item -ItemType Directory $parent | Out-Null }
            [System.IO.Compression.ZipFileExtensions]::ExtractToFile($file.Entry, $file.Path, $true)
        }
    }
    finally
    {
        $archive.Dispose()
    }
}

function Install-Library($Library, [string]$ExternalFolder)
{
    $folder = Join-Path $ExternalFolder $Library.Name
    if (Test-UpToDate $folder $Library.Url)
    {
        return
    }

    Write-Host "Downloading $($Library.Name) from $($Library.Url)"
    $temp = Join-Path $ExternalFolder ".download-$($Library.Name)"
    if (Test-Path $temp) { Remove-Item $temp -Recurse -Force }
    New-Item -ItemType Directory $temp | Out-Null

    $zip = Join-Path $temp 'download.zip'
    Invoke-WebRequest -Uri $Library.Url -OutFile $zip -UseBasicParsing

    if ($Library.Sha256)
    {
        $hash = Get-Sha256 $zip
        if ($hash -ne $Library.Sha256)
        {
            throw "$($Library.Name): the download's SHA256 is $hash but should be $($Library.Sha256)."
        }
    }

    # Unpack straight into the library's folder. The note of where it came
    # from is written last, so an unpack that stops half way is redone.
    if (Test-Path $folder) { Remove-Item $folder -Recurse -Force }
    Expand-Library $zip $folder $Library.Skip
    Set-Content (Join-Path $folder '.downloaded-from') $Library.Url
    Remove-Item $temp -Recurse -Force
}

try
{
    # Older copies of Windows PowerShell do not use TLS 1.2 by default, and
    # GitHub requires it.
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    # The progress bar slows downloads down a lot in Windows PowerShell.
    $ProgressPreference = 'SilentlyContinue'
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem

    $externalFolder = Join-Path $Root 'external'
    if (-not (Test-Path $externalFolder))
    {
        New-Item -ItemType Directory $externalFolder | Out-Null
    }

    foreach ($library in $Libraries)
    {
        Install-Library $library $externalFolder
    }
}
catch
{
    Write-BuildError "$($_.Exception.Message) Check your internet connection and build again. If it keeps failing, run the doctor and include this message when you ask for help."
    exit 1
}

exit 0
