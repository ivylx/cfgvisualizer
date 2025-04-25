// The module 'vscode' contains the VS Code extensibility API
// Import the module and reference it with the alias vscode in code below
import * as vscode from "vscode";
import { exec } from 'child_process';
import * as path from "path";

// Extension is activated the very first time the command is executed
export function activate(context: vscode.ExtensionContext) {

  let visualizeOpenFile = vscode.commands.registerCommand(
    "visualize-control-flow.visualizeOpenFile",
    async () => {
      const editor = vscode.window.activeTextEditor;

      if (!editor) {
        vscode.window.showErrorMessage("No active editor. Open a file first.");
        return;
      }

      const fileUri = editor.document.uri;
      const filePath = fileUri.fsPath;
      const fileName = path.parse(filePath).name; // name without extension
      const folderName = path.dirname(filePath);  // folder containing the file

      // Run the make command in the folder
      const makeCommand = `make ${fileName}`;
      exec(makeCommand, { cwd: folderName }, (error, stdout, stderr) => {
        if (error) {
          vscode.window.showErrorMessage(`Make command failed: ${error.message}`);
        }
        if (stderr) {
          console.error(stderr);
        }
      });

      // Show the source file (optional, since it's already open)
      vscode.window.showTextDocument(fileUri, { viewColumn: vscode.ViewColumn.One });

      // Show the CFG image in a webview
      const panel = vscode.window.createWebviewPanel(
        "Control Flow Diagram",
        `Control Flow Diagram: ${fileName}`,
        vscode.ViewColumn.Two,
        {}
      );

      const imageUri = vscode.Uri.file(path.join(folderName, `${fileName}.colored_cfg.png`));
      panel.webview.html = `<img src='${panel.webview.asWebviewUri(imageUri)}'>`;
    }
  );

  context.subscriptions.push(visualizeOpenFile);
}

// this method is called when extension is deactivated
export function deactivate() {
  vscode.window.showInformationMessage('Sorry to see you go!');
}
