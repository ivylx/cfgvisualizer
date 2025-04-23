// The module 'vscode' contains the VS Code extensibility API
// Import the module and reference it with the alias vscode in code below
import * as vscode from "vscode";
import { exec } from 'child_process';

// Extension is activated the very first time the command is executed
export function activate(context: vscode.ExtensionContext) {
  // This line of code will only be executed once when your extension is activated
  console.log(
    'Congratulations, your extension "visualize-control-flow" is now active!'
  );

  // Implementation of the command with registerCommand, commandId parameters match the command field in package.json
  let disposable = vscode.commands.registerCommand(
    "visualize-control-flow.helloWorld",
    () => {
      // Display a message box to the user
      vscode.window.showInformationMessage('Hello World from Visualize Control Flow!');
    }
  );

  let visualizeOpenFile = vscode.commands.registerCommand(
    "visualize-control-flow.visualizeOpenFile",
    () => {
      let visualizeOpenFile = vscode.commands.registerCommand("visualize-control-flow.visualizeOpenFile", async () => {
        // Get file name from user input.
        const input = await vscode.window.showInputBox({
            prompt: 'Enter your file name',
            ignoreFocusOut: true,
          });
      
          if (input !== undefined) {
            // run make file to generate the control flow diagram of input file.
            const makeCommand = `make ${input}`;
        
            exec(makeCommand, { cwd: "/CIS547-Project/test" }, (error, stdout, stderr) => {
            });

            // Open source file of input in the editor.
            vscode.window.showTextDocument(vscode.Uri.file(`/CIS547-Project/test/${input}.c`), { viewColumn: vscode.ViewColumn.One });
          } else {
            vscode.window.showInformationMessage('You cancelled the input.');
          }

        // Open the control flow diagram of input file in a new webview panel.
        const panel = vscode.window.createWebviewPanel("Control Flow Diagram", "Control Flow Diagram: control_flow_visualizer.py", vscode.ViewColumn.Two, {});
        panel.webview.html = `<img src='${panel.webview.asWebviewUri(vscode.Uri.file(`/CIS547-Project/test/${input}.colored_cfg.png`))}' alt='Control Flow Diagram' />`;
    });

  context.subscriptions.push(disposable);
  context.subscriptions.push(visualizeOpenFile);
  });
}

// this method is called when extension is deactivated
export function deactivate() {
	vscode.window.showInformationMessage('Sorry to see you go!');
}
