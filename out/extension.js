"use strict";
var __awaiter = (this && this.__awaiter) || function (thisArg, _arguments, P, generator) {
    function adopt(value) { return value instanceof P ? value : new P(function (resolve) { resolve(value); }); }
    return new (P || (P = Promise))(function (resolve, reject) {
        function fulfilled(value) { try { step(generator.next(value)); } catch (e) { reject(e); } }
        function rejected(value) { try { step(generator["throw"](value)); } catch (e) { reject(e); } }
        function step(result) { result.done ? resolve(result.value) : adopt(result.value).then(fulfilled, rejected); }
        step((generator = generator.apply(thisArg, _arguments || [])).next());
    });
};
Object.defineProperty(exports, "__esModule", { value: true });
exports.activate = activate;
exports.deactivate = deactivate;
// The module 'vscode' contains the VS Code extensibility API
// Import the module and reference it with the alias vscode in code below
const vscode = require("vscode");
const child_process_1 = require("child_process");
const path = require("path");
// Extension is activated the very first time the command is executed
function activate(context) {
    let visualizeOpenFile = vscode.commands.registerCommand("visualize-control-flow.visualizeOpenFile", () => __awaiter(this, void 0, void 0, function* () {
        const editor = vscode.window.activeTextEditor;
        if (!editor) {
            vscode.window.showErrorMessage("No active editor. Open a file first.");
            return;
        }
        const fileUri = editor.document.uri;
        const filePath = fileUri.fsPath;
        const fileName = path.parse(filePath).name; // name without extension
        const folderName = path.dirname(filePath); // folder containing the file
        // Run the make command in the folder
        const makeCommand = `make ${fileName}`;
        (0, child_process_1.exec)(makeCommand, { cwd: folderName }, (error, stdout, stderr) => {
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
        const panel = vscode.window.createWebviewPanel("Control Flow Diagram", `Control Flow Diagram: ${fileName}`, vscode.ViewColumn.Two, {});
        const imageUri = vscode.Uri.file(path.join(folderName, `${fileName}.colored_cfg.png`));
        panel.webview.html = `<img src='${panel.webview.asWebviewUri(imageUri)}'>`;
    }));
    context.subscriptions.push(visualizeOpenFile);
}
// this method is called when extension is deactivated
function deactivate() {
    vscode.window.showInformationMessage('Sorry to see you go!');
}
//# sourceMappingURL=extension.js.map