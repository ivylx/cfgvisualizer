# CIS547-Project
# Profiling Visualization

## What's in the folder

* This folder contains all of the files necessary for our extension.
* `package.json` - this is the manifest file in which you declare this extension and command.
  * The sample plugin registers a command and defines its title and command name. With this information VS Code can show the command in the command palette. It doesn’t yet need to load the plugin.
* `src/extension.ts` - this is the main file where you will provide the implementation of your command.
  * The file exports one function, `activate`, which is called the very first time this extension is activated (in this case by executing the command). Inside the `activate` function we call `registerCommand`.
  * We pass the function containing the implementation of the command as the second parameter to `registerCommand`.

## Get up and running straight away

* Open our project code in a Dev Container in VSCode.
* From the terminal, run `npm i` to install all the required node packages.
* Press `F5` to open a new window with this extension loaded. If that doesn't work, go to the Debug tab and click the "Run Extension" option from the dropdown and then click the green arrow.
* Once in the Extension Host window, open a test C file from `/[project-root]/test`.
* Open the command palette by pressing (`Ctrl+Shift+P` or `Cmd+Shift+P` on Mac).
* Select "Visualize Control Flow: Visualize Open File" in the command palette.
* You will then see the corresponding control flow graph.
