"use strict";
var __createBinding = (this && this.__createBinding) || (Object.create ? (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    var desc = Object.getOwnPropertyDescriptor(m, k);
    if (!desc || ("get" in desc ? !m.__esModule : desc.writable || desc.configurable)) {
      desc = { enumerable: true, get: function() { return m[k]; } };
    }
    Object.defineProperty(o, k2, desc);
}) : (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    o[k2] = m[k];
}));
var __setModuleDefault = (this && this.__setModuleDefault) || (Object.create ? (function(o, v) {
    Object.defineProperty(o, "default", { enumerable: true, value: v });
}) : function(o, v) {
    o["default"] = v;
});
var __importStar = (this && this.__importStar) || function (mod) {
    if (mod && mod.__esModule) return mod;
    var result = {};
    if (mod != null) for (var k in mod) if (k !== "default" && Object.prototype.hasOwnProperty.call(mod, k)) __createBinding(result, mod, k);
    __setModuleDefault(result, mod);
    return result;
};
Object.defineProperty(exports, "__esModule", { value: true });
exports.deactivate = exports.activate = void 0;
const vscode = __importStar(require("vscode"));
const path = __importStar(require("path"));
const child_process_1 = require("child_process");
const fs = __importStar(require("fs"));
function activate(context) {
    console.log('✅ English extension activated!');
    const outputChannel = vscode.window.createOutputChannel('English');
    const runCommand = vscode.commands.registerCommand('english.run', () => {
        const editor = vscode.window.activeTextEditor;
        if (!editor) {
            vscode.window.showErrorMessage('No active editor found.');
            return;
        }
        const document = editor.document;
        if (document.languageId !== 'english') {
            vscode.window.showErrorMessage('This is not an English file.');
            return;
        }
        const scriptPath = document.uri.fsPath;
        const exePath = path.resolve(context.extensionPath, 'bin', 'english.exe');
        const command = `"${exePath}" "${scriptPath}"`;
        if (!fs.existsSync(exePath)) {
            vscode.window.showErrorMessage(`english.exe not found at ${exePath}`);
            return;
        }
        document.save().then(() => {
            outputChannel.clear();
            outputChannel.show(true);
            outputChannel.appendLine(`▶ Running: ${command}`);
            const process = (0, child_process_1.spawn)(command, { shell: true });
            process.stdout.on('data', (data) => {
                outputChannel.append(data.toString());
            });
            process.stderr.on('data', (data) => {
                outputChannel.append(`[stderr] ${data.toString()}`);
            });
            process.on('close', (code) => {
                outputChannel.appendLine(`\n🛑 Process exited with code ${code}`);
            });
            process.on('error', (err) => {
                vscode.window.showErrorMessage(`Failed to run: ${err.message}`);
                outputChannel.appendLine(`[spawn error] ${err.message}`);
            });
        });
    });
    context.subscriptions.push(runCommand);
}
exports.activate = activate;
function deactivate() { }
exports.deactivate = deactivate;
//# sourceMappingURL=extension.js.map