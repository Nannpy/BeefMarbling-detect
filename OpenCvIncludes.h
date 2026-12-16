#pragma once
// รวม header ของ OpenCV ไว้ที่เดียว
// ไฟล์ที่คอมไพล์แบบ /clr (ฟอร์มทั้งหมด) ต้อง include ไฟล์นี้เป็นอันดับแรก
// เพื่อให้โค้ด inline ของ OpenCV ถูกคอมไพล์เป็น native ไม่ใช่ managed

#ifdef _MANAGED
#pragma managed(push, off)
#endif

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>
#include <vector>
#include <algorithm>
#include <cstring>

#ifdef _MANAGED
#pragma managed(pop)
#endif
