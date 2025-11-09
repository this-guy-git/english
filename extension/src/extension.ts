import * as vscode from 'vscode';
import * as path from 'path';
import { spawn } from 'child_process';
import * as fs from 'fs';

export function activate(context: vscode.ExtensionContext) {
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

      const process = spawn(command, { shell: true });

      process.stdout.on('data', (data: Buffer) => {
        outputChannel.append(data.toString());
      });

      process.stderr.on('data', (data: Buffer) => {
        outputChannel.append(`[stderr] ${data.toString()}`);
      });

      process.on('close', (code: number) => {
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

export function deactivate() {}
