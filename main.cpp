// จุดเริ่มโปรแกรม: เปิดฟอร์มหลัก
#include "MainForm.h"

using namespace System;
using namespace System::Windows::Forms;

[STAThreadAttribute]
int main(cli::array<String^>^ args) {
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    MarblingApp::MainForm^ form = gcnew MarblingApp::MainForm();
    // ตรวจโปรแกรมอัตโนมัติ: BeefMarbling.exe --selftest <ไฟล์ภาพ> <โฟลเดอร์ผลลัพธ์>
    if (args->Length == 3 && args[0] == L"--selftest") form->RunSelfTest(args[1], args[2]);
    Application::Run(form);
    return Environment::ExitCode;
}
