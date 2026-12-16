#pragma once
// MarblingAnalyzer: ส่วนประมวลผลภาพ (OpenCV ล้วน ไม่เกี่ยวกับหน้าจอ)
// รับภาพ + กรอบ ROI + สีตัวอย่างจากการคลิก แล้วคืนผลการวัดไขมันแทรก

#include <opencv2/core.hpp>
#include <vector>

namespace marbling {

// ค่าที่ปรับได้จากฟอร์มตั้งค่า
struct Settings {
    int glareV = 245;       // จุดที่ความสว่าง (V) ตั้งแต่ค่านี้ขึ้นไป ...
    int glareS = 20;        // ... และความอิ่มสี (S) ไม่เกินค่านี้ ถือเป็นแสงสะท้อน
    int kernelSize = 3;     // ขนาดตัวกรอง morphology (1 = ไม่กรอง)
    int minFleckArea = 6;   // เกล็ดไขมันที่เล็กกว่านี้ (พิกเซล) ถือเป็นจุดรบกวน
    int sensitivity = 50;   // 0..100 ยิ่งมากยิ่งนับเป็นไขมันง่าย (50 = กลาง)
    double minSeparation = 4.0;  // ความต่างสีขั้นต่ำระหว่างเนื้อกับไขมันในก้อนเนื้อ (โหมดอัตโนมัติ)
    // ขอบเขต % ของเกรด 1|2|3|4|5 ปรับเทียบกับชุดภาพ Traindataset1.1 (ม.พะเยา) 348 ภาพ
    double gradeLimits[4] = { 8.0, 14.0, 21.0, 28.0 };
};

// สีตัวอย่างจากการคลิกเมาส์ (ค่า Lab แบบ 8 บิตของ OpenCV)
struct ColorSample {
    bool valid = false;
    cv::Vec3f lab = cv::Vec3f(0, 0, 0);
};

enum Status {
    STATUS_NONE = 0,       // ยังไม่ได้วิเคราะห์
    STATUS_OK = 1,
    STATUS_ROI_TOO_SMALL = 2,
    STATUS_NO_MEAT = 3     // ไม่พบบริเวณเนื้อแดงในกรอบ
};

const int kHistogramBins = 5;
const int kStageCount = 7;

struct Result {
    int status = STATUS_NONE;
    bool usedSamples = false;      // true = แยกด้วยสีที่คลิก, false = แยกอัตโนมัติ (Otsu)

    double regionArea = 0;         // พื้นที่ก้อนเนื้อที่นำมาคิด (พิกเซล ไม่รวมแสงสะท้อน)
    double fatArea = 0;            // พื้นที่ไขมันแทรก (พิกเซล)
    double fatPercent = 0;         // % ไขมันแทรก
    int fleckCount = 0;            // จำนวนเกล็ดไขมัน
    double meanFleckPercent = 0;   // ขนาดเกล็ดเฉลี่ย (% ของพื้นที่เนื้อ)
    double fineIndex = 0;          // % ของไขมันที่อยู่ในเกล็ดละเอียด (0..100)
    double uniformity = 0;         // ความสม่ำเสมอของการกระจาย (0..100)
    double glarePercent = 0;       // % พื้นที่ที่ถูกตัดออกเพราะแสงสะท้อน
    int grade = 0;                 // 1..5
    int histogram[kHistogramBins] = { 0, 0, 0, 0, 0 };

    cv::Rect roi;                  // กรอบที่ใช้จริง (หลังตัดให้อยู่ในภาพ)
    cv::Mat overlayFull;           // ภาพเต็มที่ระบายสีทับไขมัน
    cv::Mat stages[kStageCount];   // ภาพแต่ละขั้นของการประมวลผล
};

// ขอบเขตของช่วงขนาดเกล็ด (% ของพื้นที่เนื้อ) ใช้ทั้งตอนนับและตอนวาดกราฟ
extern const double kHistogramEdges[kHistogramBins - 1];

class Analyzer {
public:
    static Result analyze(const cv::Mat& bgr, cv::Rect roi, const Settings& settings,
                          const ColorSample& meat, const ColorSample& fat);

    // อ่านสีเฉลี่ยรอบจุดที่คลิก คืนค่า Lab และ (ถ้าขอ) ค่า BGR สำหรับแสดงตัวอย่างสี
    static cv::Vec3f sampleLab(const cv::Mat& bgr, cv::Point p, int radius = 3,
                               cv::Vec3b* meanBgr = nullptr);

    static int gradeFor(double fatPercent, const Settings& settings);

    // คืนค่าเริ่มต้น / ล้างผล (ทำในโค้ด native เพื่อให้ฟอร์มเรียกใช้ได้ง่าย)
    static void resetSettings(Settings& settings);
    static void clearResult(Result& result);
};

} // namespace marbling
