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
    // ระบุกรอบเองได้โดยต่อท้ายด้วย <x> <y> <กว้าง> <สูง> (พิกเซลของภาพ)
    if (args->Length == 3 && args[0] == L"--selftest") form->RunSelfTest(args[1], args[2]);
    else if (args->Length == 7 && args[0] == L"--selftest") {
        form->SetSelfTestRoi(Int32::Parse(args[3]), Int32::Parse(args[4]), Int32::Parse(args[5]), Int32::Parse(args[6]));
        form->RunSelfTest(args[1], args[2]);
    }
    Application::Run(form);
    return Environment::ExitCode;
}
