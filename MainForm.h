#pragma once
// MainForm (ฟอร์ม 1): เปิดภาพ/เว็บแคม เลือกบริเวณด้วยเมาส์ และแสดงภาพก่อน-หลัง
//
// การใช้เมาส์บนภาพต้นฉบับ
//   โหมด "ลากกรอบ ROI"      : กดซ้ายค้างแล้วลาก = เลือกบริเวณที่จะวิเคราะห์
//   โหมด "คลิกสีเนื้อแดง"    : คลิกซ้ายบนเนื้อแดง = ให้โปรแกรมจำสีเนื้อ
//   โหมด "คลิกสีไขมัน"       : คลิกซ้ายบนไขมัน   = ให้โปรแกรมจำสีไขมัน
//   คลิกขวา                  : ล้างกรอบและสีที่เลือกทั้งหมด

#include "OpenCvIncludes.h"
#include "CvUtil.h"
#include "AppState.h"
#include "ResultForm.h"
#include "SettingsForm.h"

namespace MarblingApp {

    using namespace System;
    using namespace System::Drawing;
    using namespace System::Windows::Forms;

    public ref class MainForm : public Form {
    public:
        MainForm() {
            image = new cv::Mat();
            meat = new marbling::ColorSample();
            fat = new marbling::ColorSample();
            cap = nullptr;
            live = false;
            hasRoi = false;
            dragging = false;
            state = gcnew AppState();
            InitializeComponent();
            state->SettingsChanged += gcnew EventHandler(this, &MainForm::OnSettingsChanged);
            SetStatus(L"เริ่มต้น: กด \"เปิดภาพ\" หรือ \"เปิดกล้อง\" แล้วลากเมาส์เลือกบริเวณก้อนเนื้อบนภาพด้านซ้าย");
        }

        // ใช้ตรวจโปรแกรมอัตโนมัติ: เปิดภาพ เลือกกรอบกลางภาพ วิเคราะห์ เปิดทุกฟอร์ม แล้วบันทึกภาพหน้าจอ
        void SetSelfTestRoi(int x, int y, int w, int h) {
            selfTestRoi = System::Drawing::Rectangle(x, y, w, h);
            hasSelfTestRoi = true;
        }

        void RunSelfTest(String^ imagePath, String^ outDir) {
            selfTestImage = imagePath;
            selfTestOut = outDir;
            this->Shown += gcnew EventHandler(this, &MainForm::OnSelfTestShown);
        }

    protected:
        ~MainForm() {
            StopCamera();
            delete image; image = nullptr;
            delete meat; meat = nullptr;
            delete fat; fat = nullptr;
        }

    private:
        // ----- ข้อมูล -----
        AppState^ state;
        cv::Mat* image;                 // ภาพที่กำลังทำงาน (BGR)
        cv::VideoCapture* cap;          // เว็บแคม
        bool live;                      // true = กำลังแสดงภาพสดจากกล้อง
        marbling::ColorSample* meat;    // สีเนื้อแดงที่คลิก
        marbling::ColorSample* fat;     // สีไขมันที่คลิก
        Point meatPoint, fatPoint;      // ตำแหน่งที่คลิก (พิกัดภาพ)
        System::Drawing::Rectangle roi; // กรอบที่เลือก (พิกัดภาพ)
        bool hasRoi;
        bool dragging;
        Point dragStart, dragCur;
        String^ selfTestImage;
        String^ selfTestOut;
        System::Drawing::Rectangle selfTestRoi;
        bool hasSelfTestRoi;

        // ----- ส่วนประกอบหน้าจอ -----
        Button^ btnOpen;
        Button^ btnCamera;
        Button^ btnCapture;
        Button^ btnAnalyze;
        Button^ btnResult;
        Button^ btnSettings;
        RadioButton^ rbRoi;
        RadioButton^ rbMeat;
        RadioButton^ rbFat;
        Panel^ swMeat;
        Panel^ swFat;
        PictureBox^ picSource;
        PictureBox^ picOverlay;
        Label^ lblStatus;
        System::Windows::Forms::Timer^ timer;
        ResultForm^ resultForm;
        SettingsForm^ settingsForm;

        Button^ MakeButton(String^ text, int x, int w) {
            Button^ b = gcnew Button();
            b->Text = text;
            b->Location = Point(x, 12);
            b->Size = System::Drawing::Size(w, 36);
            this->Controls->Add(b);
            return b;
        }

        void InitializeComponent() {
            this->Text = L"ฟอร์ม 1: โปรแกรมประเมินระดับไขมันแทรกเนื้อวัว";
            this->ClientSize = System::Drawing::Size(1200, 700);
            this->Font = gcnew System::Drawing::Font(L"Leelawadee UI", 9.75f);
            this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::None;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
            this->MaximizeBox = false;
            this->StartPosition = FormStartPosition::CenterScreen;

            btnOpen = MakeButton(L"เปิดภาพ", 10, 100);
            btnCamera = MakeButton(L"เปิดกล้อง", 116, 100);
            btnCapture = MakeButton(L"จับภาพ", 222, 100);
            btnAnalyze = MakeButton(L"วิเคราะห์", 328, 100);
            btnResult = MakeButton(L"ผลการวิเคราะห์ (ฟอร์ม 2)", 838, 176);
            btnSettings = MakeButton(L"ตั้งค่า/บันทึก (ฟอร์ม 3)", 1020, 170);
            btnCapture->Enabled = false;
            btnOpen->Click += gcnew EventHandler(this, &MainForm::btnOpen_Click);
            btnCamera->Click += gcnew EventHandler(this, &MainForm::btnCamera_Click);
            btnCapture->Click += gcnew EventHandler(this, &MainForm::btnCapture_Click);
            btnAnalyze->Click += gcnew EventHandler(this, &MainForm::btnAnalyze_Click);
            btnResult->Click += gcnew EventHandler(this, &MainForm::btnResult_Click);
            btnSettings->Click += gcnew EventHandler(this, &MainForm::btnSettings_Click);

            GroupBox^ gbMode = gcnew GroupBox();
            gbMode->Text = L"โหมดเมาส์";
            gbMode->Location = Point(438, 4);
            gbMode->Size = System::Drawing::Size(390, 48);
            rbRoi = gcnew RadioButton();
            rbRoi->Text = L"ลากกรอบ ROI";
            rbRoi->Location = Point(10, 20);
            rbRoi->Size = System::Drawing::Size(112, 22);
            rbRoi->Checked = true;
            rbMeat = gcnew RadioButton();
            rbMeat->Text = L"คลิกสีเนื้อแดง";
            rbMeat->Location = Point(124, 20);
            rbMeat->Size = System::Drawing::Size(108, 22);
            swMeat = gcnew Panel();
            swMeat->Location = Point(234, 22);
            swMeat->Size = System::Drawing::Size(18, 18);
            swMeat->BorderStyle = BorderStyle::FixedSingle;
            rbFat = gcnew RadioButton();
            rbFat->Text = L"คลิกสีไขมัน";
            rbFat->Location = Point(264, 20);
            rbFat->Size = System::Drawing::Size(96, 22);
            swFat = gcnew Panel();
            swFat->Location = Point(362, 22);
            swFat->Size = System::Drawing::Size(18, 18);
            swFat->BorderStyle = BorderStyle::FixedSingle;
            gbMode->Controls->Add(rbRoi);
            gbMode->Controls->Add(rbMeat);
            gbMode->Controls->Add(swMeat);
            gbMode->Controls->Add(rbFat);
            gbMode->Controls->Add(swFat);
            this->Controls->Add(gbMode);

            Label^ lblLeft = gcnew Label();
            lblLeft->Text = L"ภาพต้นฉบับ (ลากเมาส์เลือกบริเวณ, คลิกขวาเพื่อล้าง)";
            lblLeft->Location = Point(10, 58);
            lblLeft->AutoSize = true;
            Label^ lblRight = gcnew Label();
            lblRight->Text = L"ผลการแยกไขมัน (เขียว = ไขมันแทรก, น้ำเงิน = แสงสะท้อน, เส้นขาว = ขอบก้อนเนื้อ)";
            lblRight->Location = Point(605, 58);
            lblRight->AutoSize = true;
            this->Controls->Add(lblLeft);
            this->Controls->Add(lblRight);

            picSource = gcnew PictureBox();
            picSource->Location = Point(10, 82);
            picSource->Size = System::Drawing::Size(585, 530);
            picSource->SizeMode = PictureBoxSizeMode::Zoom;
            picSource->BackColor = Color::FromArgb(30, 30, 30);
            picSource->BorderStyle = BorderStyle::FixedSingle;
            picSource->Cursor = Cursors::Cross;
            picSource->MouseDown += gcnew MouseEventHandler(this, &MainForm::picSource_MouseDown);
            picSource->MouseMove += gcnew MouseEventHandler(this, &MainForm::picSource_MouseMove);
            picSource->MouseUp += gcnew MouseEventHandler(this, &MainForm::picSource_MouseUp);
            picSource->Paint += gcnew PaintEventHandler(this, &MainForm::picSource_Paint);

            picOverlay = gcnew PictureBox();
            picOverlay->Location = Point(605, 82);
            picOverlay->Size = System::Drawing::Size(585, 530);
            picOverlay->SizeMode = PictureBoxSizeMode::Zoom;
            picOverlay->BackColor = Color::FromArgb(30, 30, 30);
            picOverlay->BorderStyle = BorderStyle::FixedSingle;
            this->Controls->Add(picSource);
            this->Controls->Add(picOverlay);

            lblStatus = gcnew Label();
            lblStatus->Location = Point(10, 620);
            lblStatus->Size = System::Drawing::Size(1180, 70);
            lblStatus->Font = gcnew System::Drawing::Font(L"Leelawadee UI", 12.0f);
            lblStatus->BorderStyle = BorderStyle::FixedSingle;
            lblStatus->TextAlign = ContentAlignment::MiddleLeft;
            this->Controls->Add(lblStatus);

            timer = gcnew System::Windows::Forms::Timer();
            timer->Interval = 40;
            timer->Tick += gcnew EventHandler(this, &MainForm::timer_Tick);

            this->FormClosing += gcnew FormClosingEventHandler(this, &MainForm::OnFormClosing);
        }

        void SetStatus(String^ text) { lblStatus->Text = text; }

        // ================= ภาพนิ่ง =================
        void btnOpen_Click(Object^ sender, EventArgs^ e) {
            OpenFileDialog^ dlg = gcnew OpenFileDialog();
            dlg->Filter = L"ไฟล์ภาพ|*.jpg;*.jpeg;*.png;*.bmp;*.webp;*.tif;*.tiff|ทุกไฟล์|*.*";
            if (dlg->ShowDialog(this) != System::Windows::Forms::DialogResult::OK) return;
            if (!OpenImage(dlg->FileName))
                MessageBox::Show(this, L"เปิดภาพไม่ได้: " + dlg->FileName, L"เปิดภาพ",
                                 MessageBoxButtons::OK, MessageBoxIcon::Warning);
        }

        bool OpenImage(String^ path) {
            cv::Mat loaded;
            if (!CvUtil::LoadImageFile(path, loaded)) return false;
            StopCamera();
            // ภาพใหญ่มากให้ย่อลง เพื่อให้ปรับค่าแล้วเห็นผลทันที
            int longSide = std::max(loaded.cols, loaded.rows);
            if (longSide > 1600) {
                double s = 1600.0 / longSide;
                cv::resize(loaded, loaded, cv::Size(), s, s, cv::INTER_AREA);
            }
            *image = loaded;
            state->CurrentName = IO::Path::GetFileNameWithoutExtension(path);
            ClearSelection();
            CvUtil::SetImage(picSource, CvUtil::MatToBitmap(*image));
            SetStatus(L"เปิดภาพแล้ว: ลากเมาส์เป็นกรอบรอบก้อนเนื้อที่ต้องการวิเคราะห์");
            return true;
        }

        // ================= เว็บแคม =================
        void btnCamera_Click(Object^ sender, EventArgs^ e) {
            if (live) { StopCamera(); SetStatus(L"ปิดกล้องแล้ว"); return; }
            cap = new cv::VideoCapture(0, cv::CAP_DSHOW);
            if (!cap->isOpened()) cap->open(0);
            if (!cap->isOpened()) {
                delete cap; cap = nullptr;
                MessageBox::Show(this, L"เปิดเว็บแคมไม่ได้ ตรวจว่าเสียบกล้องแล้วและไม่มีโปรแกรมอื่นใช้อยู่",
                                 L"เปิดกล้อง", MessageBoxButtons::OK, MessageBoxIcon::Warning);
                return;
            }
            ClearSelection();
            live = true;
            btnCamera->Text = L"ปิดกล้อง";
            btnCapture->Enabled = true;
            timer->Start();
            SetStatus(L"กำลังแสดงภาพสด: จัดเนื้อให้อยู่ในภาพ แล้วกด \"จับภาพ\"");
        }

        void timer_Tick(Object^ sender, EventArgs^ e) {
            if (cap == nullptr) return;
            cv::Mat frame;
            if (cap->read(frame) && !frame.empty()) {
                frame.copyTo(*image);
                CvUtil::SetImage(picSource, CvUtil::MatToBitmap(*image));
            }
        }

        void btnCapture_Click(Object^ sender, EventArgs^ e) {
            if (!live) return;
            StopCamera();       // ภาพเฟรมสุดท้ายยังอยู่ใน image
            state->CurrentName = L"กล้อง " + DateTime::Now.ToString(L"HH:mm:ss");
            SetStatus(L"จับภาพแล้ว: ลากเมาส์เป็นกรอบรอบก้อนเนื้อที่ต้องการวิเคราะห์");
        }

        void StopCamera() {
            if (timer != nullptr) timer->Stop();
            if (cap != nullptr) { cap->release(); delete cap; cap = nullptr; }
            live = false;
            if (btnCamera != nullptr) btnCamera->Text = L"เปิดกล้อง";
            if (btnCapture != nullptr) btnCapture->Enabled = false;
        }

        // ================= เมาส์ =================
        void picSource_MouseDown(Object^ sender, MouseEventArgs^ e) {
            if (e->Button == System::Windows::Forms::MouseButtons::Right) {
                ClearSelection();
                SetStatus(L"ล้างกรอบและสีที่เลือกแล้ว");
                return;
            }
            if (e->Button != System::Windows::Forms::MouseButtons::Left) return;
            if (image->empty()) { SetStatus(L"ยังไม่มีภาพ: กด \"เปิดภาพ\" หรือ \"เปิดกล้อง\" ก่อน"); return; }
            if (live) { SetStatus(L"กำลังแสดงภาพสด: กด \"จับภาพ\" ก่อนเลือกบริเวณ"); return; }

            Point ip = CvUtil::ControlToImage(picSource, image->cols, image->rows, e->Location);
            if (rbRoi->Checked) {
                dragging = true;
                dragStart = ip;
                dragCur = ip;
                return;
            }
            // โหมดคลิกเก็บสี: อ่านสีเฉลี่ยรอบจุดที่คลิก
            cv::Vec3b bgr;
            cv::Vec3f lab = marbling::Analyzer::sampleLab(*image, cv::Point(ip.X, ip.Y), 3, &bgr);
            Color shown = Color::FromArgb((int)bgr[2], (int)bgr[1], (int)bgr[0]);
            if (rbMeat->Checked) {
                meat->valid = true; meat->lab = lab; meatPoint = ip; swMeat->BackColor = shown;
            } else {
                fat->valid = true; fat->lab = lab; fatPoint = ip; swFat->BackColor = shown;
            }
            picSource->Invalidate();
            if (hasRoi) Analyze();
            else if (meat->valid && fat->valid) SetStatus(L"จำสีครบแล้ว: เปลี่ยนเป็นโหมด \"ลากกรอบ ROI\" แล้วลากเลือกบริเวณ");
            else SetStatus(meat->valid ? L"จำสีเนื้อแดงแล้ว: เลือกโหมด \"คลิกสีไขมัน\" แล้วคลิกบนไขมัน"
                                       : L"จำสีไขมันแล้ว: เลือกโหมด \"คลิกสีเนื้อแดง\" แล้วคลิกบนเนื้อแดง");
        }

        void picSource_MouseMove(Object^ sender, MouseEventArgs^ e) {
            if (!dragging) return;
            dragCur = CvUtil::ControlToImage(picSource, image->cols, image->rows, e->Location);
            picSource->Invalidate();
        }

        void picSource_MouseUp(Object^ sender, MouseEventArgs^ e) {
            if (!dragging || e->Button != System::Windows::Forms::MouseButtons::Left) return;
            dragging = false;
            dragCur = CvUtil::ControlToImage(picSource, image->cols, image->rows, e->Location);
            System::Drawing::Rectangle r = RectFromPoints(dragStart, dragCur);
            if (r.Width < 20 || r.Height < 20) {
                SetStatus(L"กรอบเล็กเกินไป: ลากให้ครอบก้อนเนื้อทั้งก้อน");
                picSource->Invalidate();
                return;
            }
            roi = r;
            hasRoi = true;
            picSource->Invalidate();
            Analyze();
        }

        static System::Drawing::Rectangle RectFromPoints(Point a, Point b) {
            return System::Drawing::Rectangle(Math::Min(a.X, b.X), Math::Min(a.Y, b.Y),
                                              Math::Abs(a.X - b.X), Math::Abs(a.Y - b.Y));
        }

        // วาดกรอบและจุดที่คลิกทับบนภาพต้นฉบับ
        void picSource_Paint(Object^ sender, PaintEventArgs^ e) {
            if (image == nullptr || image->empty()) return;
            Graphics^ g = e->Graphics;
            if (dragging || hasRoi) {
                System::Drawing::Rectangle r = dragging ? RectFromPoints(dragStart, dragCur) : roi;
                PointF p1 = CvUtil::ImageToControl(picSource, image->cols, image->rows, (float)r.Left, (float)r.Top);
                PointF p2 = CvUtil::ImageToControl(picSource, image->cols, image->rows, (float)r.Right, (float)r.Bottom);
                Pen^ pen = gcnew Pen(Color::Yellow, 2.0f);
                if (dragging) pen->DashStyle = Drawing2D::DashStyle::Dash;
                g->DrawRectangle(pen, p1.X, p1.Y, p2.X - p1.X, p2.Y - p1.Y);
                delete pen;
            }
            if (meat->valid) DrawMarker(g, meatPoint, Color::Red, L"เนื้อ");
            if (fat->valid) DrawMarker(g, fatPoint, Color::White, L"ไขมัน");
        }

        void DrawMarker(Graphics^ g, Point imagePoint, Color color, String^ text) {
            PointF p = CvUtil::ImageToControl(picSource, image->cols, image->rows,
                                              (float)imagePoint.X, (float)imagePoint.Y);
            Pen^ outline = gcnew Pen(Color::Black, 4.0f);
            Pen^ pen = gcnew Pen(color, 2.0f);
            g->DrawEllipse(outline, p.X - 6, p.Y - 6, 12.0f, 12.0f);
            g->DrawEllipse(pen, p.X - 6, p.Y - 6, 12.0f, 12.0f);
            g->DrawString(text, this->Font, Brushes::Black, p.X + 9, p.Y - 9);
            g->DrawString(text, this->Font, Brushes::Yellow, p.X + 8, p.Y - 10);
            delete outline;
            delete pen;
        }

        void ClearSelection() {
            hasRoi = false;
            dragging = false;
            meat->valid = false;
            fat->valid = false;
            swMeat->BackColor = SystemColors::Control;
            swFat->BackColor = SystemColors::Control;
            marbling::Analyzer::clearResult(*state->result);
            CvUtil::SetImage(picOverlay, nullptr);
            picSource->Invalidate();
            state->RaiseResultChanged();
        }

        // ================= วิเคราะห์ =================
        void btnAnalyze_Click(Object^ sender, EventArgs^ e) { Analyze(); }

        void OnSettingsChanged(Object^ sender, EventArgs^ e) {
            if (hasRoi && !live && !image->empty()) Analyze();
        }

        void Analyze() {
            if (image->empty()) { SetStatus(L"ยังไม่มีภาพ: กด \"เปิดภาพ\" หรือ \"เปิดกล้อง\" ก่อน"); return; }
            if (live) { SetStatus(L"กำลังแสดงภาพสด: กด \"จับภาพ\" ก่อน"); return; }
            if (!hasRoi) { SetStatus(L"ยังไม่ได้เลือกบริเวณ: ลากเมาส์เป็นกรอบรอบก้อนเนื้อบนภาพด้านซ้าย"); return; }

            cv::Rect r(roi.X, roi.Y, roi.Width, roi.Height);
            *state->result = marbling::Analyzer::analyze(*image, r, *state->settings, *meat, *fat);
            const marbling::Result& res = *state->result;

            if (res.status == marbling::STATUS_OK) {
                CvUtil::SetImage(picOverlay, CvUtil::MatToBitmap(res.overlayFull));
                // ก้อนเนื้อที่พบกินพื้นที่กรอบน้อย แปลว่ากรอบหลวม: มีไขมันขอบนอก ป้าย หรือพื้นหลังปนเข้ามา
                // จากชุดภาพจริง 348 ภาพ กรอบที่ชิดเนื้อมีสัดส่วนนี้เกิน 0.65 เกือบทั้งหมด
                // กรอบที่ขยายออกด้านละ 20% ต่ำกว่า 0.56 เกือบทั้งหมด และเกรดเปลี่ยนราวหนึ่งในสามของภาพ
                double regionRatio = r.area() > 0 ? (double)res.regionArea / (double)r.area() : 1.0;
                String^ warn = L"";
                if (regionRatio < 0.60)
                    warn = L"\nคำเตือน: กรอบอาจหลวมเกินไป ผลอาจสูงหรือต่ำเกินจริง ลากกรอบให้ชิดเนื้อแดง ไม่ให้โดนป้ายและไขมันขอบนอก";
                else if (res.glarePercent > 5.0)
                    warn = L"\nคำเตือน: มีแสงสะท้อนมาก ผลอาจคลาดเคลื่อน ลองซับผิวเนื้อหรือเปลี่ยนมุมแสง";
                SetStatus(String::Format(
                    L"ไขมันแทรก {0:F1} %    เกรด {1} ({2})    เกล็ดไขมัน {3} ชิ้น    วิธีแยกสี: {4}{5}",
                    res.fatPercent, res.grade, AppState::GradeText(res.grade), res.fleckCount,
                    res.usedSamples ? L"สีที่คลิก" : L"อัตโนมัติ", warn));
            } else {
                CvUtil::SetImage(picOverlay, nullptr);
                SetStatus(res.status == marbling::STATUS_NO_MEAT
                    ? L"ไม่พบเนื้อแดงในกรอบ: ลากกรอบใหม่ หรือคลิกเก็บสีเนื้อแดงและสีไขมันก่อน"
                    : L"กรอบเล็กเกินไป: ลากให้ครอบก้อนเนื้อทั้งก้อน");
            }
            state->RaiseResultChanged();
        }

        // ================= ฟอร์มอื่น =================
        void btnResult_Click(Object^ sender, EventArgs^ e) { ShowResultForm(); }
        void btnSettings_Click(Object^ sender, EventArgs^ e) {
            try { ShowSettingsForm(); }
            catch (Exception^ ex) {
                MessageBox::Show(this, ex->ToString(), L"เปิดฟอร์ม 3 ไม่ได้", MessageBoxButtons::OK, MessageBoxIcon::Error);
            }
        }

        void ShowResultForm() {
            if (resultForm == nullptr || resultForm->IsDisposed) resultForm = gcnew ResultForm(state);
            if (!resultForm->Visible) resultForm->Show(this);
            resultForm->Activate();
        }

        void ShowSettingsForm() {
            if (settingsForm == nullptr || settingsForm->IsDisposed) settingsForm = gcnew SettingsForm(state);
            if (!settingsForm->Visible) settingsForm->Show(this);
            settingsForm->Activate();
        }

        void OnFormClosing(Object^ sender, FormClosingEventArgs^ e) { StopCamera(); }

        // ================= ตรวจโปรแกรมอัตโนมัติ =================
        static void SaveScreenshot(Form^ form, String^ path) {
            form->Refresh();
            Bitmap^ bmp = gcnew Bitmap(form->Width, form->Height);
            form->DrawToBitmap(bmp, System::Drawing::Rectangle(0, 0, form->Width, form->Height));
            bmp->Save(path, Imaging::ImageFormat::Png);
            delete bmp;
        }

        void OnSelfTestShown(Object^ sender, EventArgs^ e) {
            int code = 0;
            try {
                if (!OpenImage(selfTestImage)) throw gcnew Exception(L"cannot open image");
                roi = System::Drawing::Rectangle(image->cols / 20, image->rows / 20,
                                                 image->cols * 9 / 10, image->rows * 9 / 10);
                if (hasSelfTestRoi) roi = selfTestRoi;
                hasRoi = true;
                Analyze();
                ShowResultForm();
                ShowSettingsForm();
                // จำลองการกดบันทึกประวัติหนึ่งรายการ เพื่อให้ตารางมีข้อมูล
                HistoryEntry^ h = gcnew HistoryEntry();
                h->Name = state->CurrentName; h->Time = DateTime::Now;
                h->FatPercent = state->result->fatPercent; h->Grade = state->result->grade;
                h->FleckCount = state->result->fleckCount; h->MeanFleckPercent = state->result->meanFleckPercent;
                h->FineIndex = state->result->fineIndex; h->Uniformity = state->result->uniformity;
                h->GlarePercent = state->result->glarePercent;
                state->History->Add(h);
                state->RaiseHistoryChanged();
                Application::DoEvents();
                SaveScreenshot(this, IO::Path::Combine(selfTestOut, L"form1_main.png"));
                SaveScreenshot(resultForm, IO::Path::Combine(selfTestOut, L"form2_result.png"));
                SaveScreenshot(settingsForm, IO::Path::Combine(selfTestOut, L"form3_settings.png"));
                IO::File::WriteAllText(IO::Path::Combine(selfTestOut, L"selftest.txt"),
                    String::Format(Globalization::CultureInfo::InvariantCulture,
                        L"status={0} fat={1:F2} grade={2} flecks={3}", state->result->status,
                        state->result->fatPercent, state->result->grade, state->result->fleckCount));
                if (state->result->status != marbling::STATUS_OK) code = 2;
            }
            catch (Exception^ ex) {
                IO::File::WriteAllText(IO::Path::Combine(selfTestOut, L"selftest.txt"), L"ERROR " + ex->ToString());
                code = 1;
            }
            Environment::ExitCode = code;
            this->Close();
        }
    };
}
