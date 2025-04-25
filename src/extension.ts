// The module 'vscode' contains the VS Code extensibility API
// Import the module and reference it with the alias vscode in code below
import * as vscode from "vscode";
import { exec } from 'child_process';
import * as path from "path";

// Extension is activated the very first time the command is executed
export function activate(context: vscode.ExtensionContext) {

  let visualizeOpenFile = vscode.commands.registerCommand(
    "visualize-control-flow.runAndVisualizeOpenFile",
    async () => {
      // get active file
      const editor = vscode.window.activeTextEditor;
      if (!editor) {
        vscode.window.showErrorMessage("No active editor. Open a file first.");
        return;
      }

      // get paths
      const fileUri = editor.document.uri;
      const filePath = fileUri.fsPath;
      const fileName = path.parse(filePath).name; // name without extension
      const folderName = path.dirname(filePath);  // folder containing the file

      // Ask how the user wants to provide input
      const manualInputLabel = "Manual Input";
      const fileInputLabel = "Input from a file";
      const inputType = await vscode.window.showQuickPick(
        [manualInputLabel, fileInputLabel],
        {
          placeHolder: "How would you like to provide input for this program?",
        }
      );
      if (!inputType) {
        vscode.window.showWarningMessage("No input method selected.");
        return;
      }
      const manualInput = inputType === manualInputLabel;

      // ask user for the input to be used for their program
      const promptLabel = manualInput ? "What is the input you'd like to use for this file?" : "What is the path to the input file?";
      const placeHolderLabel = manualInput ? "e.g., 42 or some string" : "i.e. /path/to/input.txt";
      const userInput = await vscode.window.showInputBox({
        prompt: promptLabel,
        placeHolder: placeHolderLabel,
      });
      if (!userInput) {
        vscode.window.showWarningMessage("No input provided.");
        return;
      }

      // Run the make command in the folder
      const makeCommand = `make ${fileName}`;
      exec(makeCommand, { cwd: folderName }, (error, stdout, stderr) => {
        if (error) {
          vscode.window.showErrorMessage(`Make command failed: ${error.message}`);
        }
        if (stderr) {
          console.error(stderr);
        }

        // now run program with user input and generate colored CFG
        // need to run everything in `exec` since it is asynchronous
        const scriptMode = manualInput ? "--input" : "--file";
        const scriptCommand = `./run_and_gen_cfgs.sh ${fileName} ${scriptMode} "${userInput}"`;
        exec(scriptCommand, { cwd: folderName }, (scriptError, scriptStdout, scriptStderr) => {
          if (scriptError) {
            vscode.window.showErrorMessage(`Failed to run program or generate CFG: ${scriptError.message}`);
            return;
          }
          if (scriptStderr) {
            console.error(scriptStderr);
          }

          // Show the source file (optional, since it's already open)
          vscode.window.showTextDocument(fileUri, { viewColumn: vscode.ViewColumn.One });

          // Show the CFG image in a webview
          const panelTime = vscode.window.createWebviewPanel(
            "Control Flow Diagram",
            `Run Time: ${fileName}`,
            vscode.ViewColumn.Two,
            {}
          );

          const panelMem = vscode.window.createWebviewPanel(
            "Control Flow Diagram",
            `Max Heap Memory Usage: ${fileName}`,
            vscode.ViewColumn.Three,
            {}
          );

          // display time cfg
          let imageUri = vscode.Uri.file(path.join(folderName, `${fileName}.colored_cfg_time.png`));
          panelTime.webview.html = `<img src='${panelTime.webview.asWebviewUri(imageUri)}'>`;

          // display mem cfg
          imageUri = vscode.Uri.file(path.join(folderName, `${fileName}.colored_cfg_mem.png`));
          panelMem.webview.html = `<img src='${panelMem.webview.asWebviewUri(imageUri)}'>`;
        });
      });
    }
  );

  context.subscriptions.push(visualizeOpenFile);
}

// this method is called when extension is deactivated
export function deactivate() {
  vscode.window.showInformationMessage('Sorry to see you go!');
}
