# CIS547-Project
# Visualize Control Flow Plugin

## What's in the folder

* This folder contains all of the files necessary for our extension.
* `package.json` - this is the manifest file in which you declare this extension and command.
  * The sample plugin registers a command and defines its title and command name. With this information VS Code can show the command in the command palette. It doesn’t yet need to load the plugin.
* `src/extension.ts` - this is the main file where you will provide the implementation of your command.
  * The file exports one function, `activate`, which is called the very first time this extension is activated (in this case by executing the command). Inside the `activate` function we call `registerCommand`.
  * We pass the function containing the implementation of the command as the second parameter to `registerCommand`.

## Get up and running straight away

* Install npm in VSCode before running the program.
* Make sure this file /CIS547-Project/node_modules/@types/vscode/index.d.ts is open in windows to avoid problems.
* Press `F5` to open a new window with this extension loaded.
* Run your command from the command palette by pressing (`Ctrl+Shift+P` or `Cmd+Shift+P` on Mac).
* Select "Visualize Control Flow: Visualize Open File" in the command palette.
* Enter your file name in the dialogue box popped out to generate control flow graph of your code and press ENTER.
* Ex. if you file is "test2.c", enter "test2" in the dialogue box. DO NOT include ".c" at the end.
* Set breakpoints in your code inside `src/extension.ts` to debug this extension.
* Find output from this extension in the debug console.

## Make changes

* You can relaunch the extension from the debug toolbar after changing code in `src/extension.ts`.
* You can also reload (`Ctrl+R` or `Cmd+R` on Mac) the VS Code window with your extension to load your changes.