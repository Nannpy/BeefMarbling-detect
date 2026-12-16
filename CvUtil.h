#pragma once
// CvUtil: ตัวช่วยเชื่อม OpenCV กับ Windows Forms
// - แปลง cv::Mat เป็น Bitmap เพื่อแสดงใน PictureBox
// - แปลงพิกัดเมาส์บน PictureBox (โหมด Zoom) เป็นพิกัดบนภาพจริง

#include "OpenCvIncludes.h"

namespace MarblingApp {

    using namespace System;
    using namespace System::Drawing;
    using namespace System::Windows::Forms;

    ref class CvUtil abstract sealed {
    public:
        static Bitmap^ MatToBitmap(const cv::Mat& src) {
            if (src.empty()) return nullptr;
            cv::Mat bgr;
            if (src.channels() == 1) cv::cvtColor(src, bgr, cv::COLOR_GRAY2BGR);
            else if (src.channels() == 4) cv::cvtColor(src, bgr, cv::COLOR_BGRA2BGR);
            else bgr = src;

            Bitmap^ bmp = gcnew Bitmap(bgr.cols, bgr.rows, Imaging::PixelFormat::Format24bppRgb);
            Imaging::BitmapData^ data = bmp->LockBits(
                System::Drawing::Rectangle(0, 0, bgr.cols, bgr.rows),
                Imaging::ImageLockMode::WriteOnly, Imaging::PixelFormat::Format24bppRgb);
            unsigned char* dst = (unsigned char*)data->Scan0.ToPointer();
            for (int y = 0; y < bgr.rows; ++y)
                std::memcpy(dst + (size_t)y * data->Stride, bgr.ptr(y), (size_t)bgr.cols * 3);
            bmp->UnlockBits(data);
            return bmp;
        }

        // เปิดไฟล์ภาพผ่าน .NET แล้วถอดรหัสด้วย OpenCV (รองรับชื่อโฟลเดอร์ภาษาไทย)
        static bool LoadImageFile(String^ path, cv::Mat& out) {
            try {
                cli::array<Byte>^ bytes = IO::File::ReadAllBytes(path);
                if (bytes->Length == 0) return false;
                pin_ptr<Byte> p = &bytes[0];
                cv::Mat buf(1, bytes->Length, CV_8UC1, (void*)p);
                out = cv::imdecode(buf, cv::IMREAD_COLOR);
                return !out.empty();
            }
            catch (Exception^) {
                return false;
            }
        }

        // เปลี่ยนภาพใน PictureBox และคืนหน่วยความจำของภาพเก่า
        static void SetImage(PictureBox^ box, Bitmap^ bmp) {
            Image^ old = box->Image;
            box->Image = bmp;
            if (old != nullptr) delete old;
        }

        // บริเวณที่ภาพถูกวาดจริงใน PictureBox โหมด Zoom
        static RectangleF ImageArea(Control^ box, int imgW, int imgH) {
            float cw = (float)box->ClientSize.Width, ch = (float)box->ClientSize.Height;
            if (imgW <= 0 || imgH <= 0 || cw <= 0 || ch <= 0) return RectangleF(0, 0, 0, 0);
            float scale = Math::Min(cw / imgW, ch / imgH);
            float w = imgW * scale, h = imgH * scale;
            return RectangleF((cw - w) / 2, (ch - h) / 2, w, h);
        }

        static Point ControlToImage(Control^ box, int imgW, int imgH, Point p) {
            RectangleF area = ImageArea(box, imgW, imgH);
            if (area.Width <= 0) return Point(0, 0);
            int x = (int)((p.X - area.X) * imgW / area.Width);
            int y = (int)((p.Y - area.Y) * imgH / area.Height);
            x = Math::Max(0, Math::Min(imgW - 1, x));
            y = Math::Max(0, Math::Min(imgH - 1, y));
            return Point(x, y);
        }

        static PointF ImageToControl(Control^ box, int imgW, int imgH, float x, float y) {
            RectangleF area = ImageArea(box, imgW, imgH);
            if (area.Width <= 0) return PointF(0, 0);
            return PointF(area.X + x * area.Width / imgW, area.Y + y * area.Height / imgH);
        }
    };
}
