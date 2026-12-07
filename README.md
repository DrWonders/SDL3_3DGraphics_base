# 3D Graphics Course: starter project

This is the project you work in for the whole course. On its own it opens a window, clears it to a colour, and shows a small ImGui panel. Everything else, from your first triangle to lighting and collisions, you will write yourself, in the `src` and `shaders` folders. You start in the `Game` class (`src/Game.h` and `src/Game.cpp`), and as the course goes on you add classes of your own, such as a model and a light.

You keep each module's work on a Git branch of its own, so you always have a working copy of every module you've finished.

## What you need

* Windows 10 or 11, 64 bit.
* A graphics card and driver that support Direct3D 12. Almost every computer from the last ten years does. The doctor program will tell you for sure.
* About 10 GB of free disk space for Visual Studio and the project.

## Setting up a fresh machine

### 1. Install Visual Studio Community

Download Visual Studio Community 2022 or 2026 from <https://visualstudio.microsoft.com/>. In the installer, tick the **Desktop development with C++** workload. Its default options are all this project needs.

### 2. Install Graphics Tools (recommended)

Graphics Tools adds the Direct3D 12 debug layer, which prints a clear message when you misuse the GPU API. The course works without it, but you will want those messages.

* **Windows 11**: Settings, System, Optional features, then View features next to "Add an optional feature".
* **Windows 10**: Settings, Apps, Optional features, then Add a feature.

Search for **Graphics Tools**, tick it, install it, and restart your computer.

### 3. Clone the project

Clone the project rather than downloading it as a ZIP. You will keep each module on a Git branch, and a ZIP has no Git, so you couldn't make branches or receive fixes.

In Visual Studio's start window, choose **Clone a repository** (or, with Visual Studio already open, **Git, Clone Repository**). Paste the repository's address from the course page, and choose a short folder such as `C:\Course\SDL3_3DGraphics`.

### 4. Open the solution and press F5

After cloning, Visual Studio sometimes shows the folder rather than the solution. If Solution Explorer doesn't list projects called Starter and Framework, double click **SDL3_3DGraphics.sln** in it. You can also open it later with File, Open, Project/Solution. Check the configuration drop down at the top says **Debug**, then press **F5**.

The first build downloads SDL and the other libraries the course uses (about 45 MB) into the `external` folder, so it needs an internet connection and takes a few minutes. You can watch it in the Output window. Until it finishes, the editor may underline some `#include` lines in red; that goes away once the libraries are there. Later builds skip the download and only recompile what you changed.

A window opens with a coloured background and a panel where you can change the colour. The Error List shows a few warnings that some parameters are unreferenced. That's expected: module 1 explains them.

### 5. Run the doctor

In Solution Explorer, open the **Tools** folder, right click **doctor** and choose **Set as Startup Project**, then press F5. The doctor checks your machine and prints a report. Every line should say PASS (WARN is fine, read its advice). If anything says FAIL, see Troubleshooting below.

Then right click **Starter** and choose **Set as Startup Project** again. You are ready for module 1: read Working through the modules, next.

## Working through the modules

You build the whole course yourself, one module at a time, on top of this starter. Each module's work lives on its own branch, and each branch starts with everything you wrote in the modules before it.

### Starting a module

Every module begins by telling you to create a branch, and what to call it, for example `Module01_Triangle`.

1. **Commit your work first** (see Saving your work, below), so nothing is left unsaved.
2. Make sure you're on the branch you finished the previous module on. For module 1, that's `main`. The branch you're on is shown in Visual Studio's status bar, at the bottom right.
3. Choose **Git, New Branch**.
4. Type the name the module gives you.
5. Check that **Based on** shows the branch you're on, make sure **Checkout branch** is ticked, then choose **Create**.
6. Build and press F5 as usual.

To look back at an earlier module, click the branch name in the status bar and switch to that module's branch. Switch back before you carry on.

### Saving your work

Open the **Git Changes** window (View, Git Changes), type a short message saying what you did, and choose **Commit All**. Commit whenever something works: it gives you a point you can always get back to. Your commits stay on your computer, so you don't need to push them anywhere.

### When the course is updated

Occasionally the course publishes a fix, and the course page will say so. To bring it into the module you're working on:

1. Commit your work.
2. Choose **Git, Fetch**.
3. Choose **Git, Manage Branches**.
4. Under `origin`, right click `main`, and choose the option to merge it into your current branch.

Fixes only ever change the framework, the tools or these documents, never your code in `src` or your shaders, so this finishes without any questions. If Visual Studio does report a conflict, stop and ask for help (see Asking for help) before changing anything else.

## Using the project

In Solution Explorer:

* **Starter** is your program. Its **Game** folder holds your code: `Game.h` and `Game.cpp` to begin with, then the classes you add as the course goes on. The comments in `Game.h` say when the framework calls each of its five methods, and `framework/AppContext.h` lists what the framework gives you. Add new files with Add, New Item as usual.
* Starter's **Shaders** folder holds your shaders, which live in the `shaders` folder. In Debug builds, saving a shader while the program runs makes it reload. Press **F5 inside the program** to force a reload. If a shader has an error, the error is printed in the Output window with the file and line, and the program keeps running with the last shaders that worked. Visual Studio does not compile your shaders itself; the framework does, while the program runs.
* **Framework** is code you are given. You are welcome to read it; every file starts by explaining what it does and when in the course you might open it.
* **Tools** holds the doctor, and **Dependencies** holds the libraries. You never need to change either.

Other things to know:

* Use **Debug** for all your course work: only Debug reloads your shaders when you save them. Release builds read the copy of `shaders` next to the executable instead. The first Release build compiles everything again, which takes a minute or two.
* The programs are built in `bin\Debug` or `bin\Release`.
* **Escape** or closing the window quits.
* **CONVENTIONS.md** is the cheat sheet for coordinates, matrices and shader registers.

## Asking for help

Run the doctor, then copy everything between `BEGIN DOCTOR REPORT` and `END DOCTOR REPORT` into your message. The same report is saved as `doctor_report.txt` in `bin\Debug`. Say which module you're on, and the name of your branch.

## Troubleshooting

**The first build fails while downloading.** The error in the Error List names the library. Check your internet connection and build again. School or office networks sometimes block GitHub; try from home.

**"Could not create a Direct3D 12 GPU device".** Update your graphics driver from the website of your GPU's maker (NVIDIA, AMD or Intel), not through Windows Update. On laptops with two GPUs, make sure the driver for both is up to date. Run the doctor and include its report if you ask for help.

**The doctor says "D3D12 debug layer: not installed".** Install Graphics Tools, as in step 2. It's a warning, not a failure.

**Visual Studio says the C++ tools or a platform toolset are missing.** Reopen the Visual Studio Installer, choose Modify, and make sure Desktop development with C++ is ticked.

**Visual Studio won't switch branch, or warns about changes.** You have work that isn't committed yet. Commit it (see Saving your work), then switch.

**Strange build errors after switching branch or bringing in a fix.** Use Build, Rebuild Solution. As a last resort, close Visual Studio and delete the `bin`, `obj` and `external` folders; the next build downloads and builds everything again.

**Long path errors.** Move the project to a short path such as `C:\Course\`.

**Saving a shader does nothing.** Hot reload only works in Debug builds. Check the configuration drop down says Debug; the window's title also says which one is running. In Debug, the Output window shows which folder is being watched when the program starts, and any shader error.

**The window is black and nothing happens.** Check the Output window for errors. If you have just added a render pass, make sure every `SDL_BeginGPURenderPass` has a matching `SDL_EndGPURenderPass`.

## Building from the command line

From a "Developer PowerShell for VS" in the project folder:

```
msbuild SDL3_3DGraphics.sln /p:Configuration=Debug /p:Platform=x64 /m
bin\Debug\doctor.exe
bin\Debug\Starter.exe --smoke-test
```

`--smoke-test` runs 120 frames and exits with code 0, a quick way to check the program starts and draws.
