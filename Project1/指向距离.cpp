//#define _CRT_SECURE_NO_WARNINGS
//#include <stdio.h>
//#include <math.h>
//#include <stdlib.h>
//
//// WGS84参数与高精度PI
//#define PI 3.14159265358979323846264338327950288419716939937510
//#define WGS84_A 6378137.0          // 长半轴（米）
//#define WGS84_F (1.0 / 298.257223563) // 扁率
//#define WGS84_E2 (2 * WGS84_F - WGS84_F * WGS84_F) // 第一偏心率平方
//
//// 角度-弧度转换
//#define DEG_TO_RAD(deg) ((deg) * PI / 180.0)
//#define RAD_TO_DEG(rad) ((rad) * 180.0 / PI)
//
///**
// * 经纬高转地心直角坐标（ECEF）
// */
//void geodetic_to_ecef(double lat, double lon, double h, double* x, double* y, double* z) {
//    double lat_rad = DEG_TO_RAD(lat);
//    double lon_rad = DEG_TO_RAD(lon);
//
//    double cos_lat = cos(lat_rad);
//    double sin_lat = sin(lat_rad);
//    double cos_lon = cos(lon_rad);
//    double sin_lon = sin(lon_rad);
//
//    double sin_lat_sq = sin_lat * sin_lat;
//    double N = WGS84_A / sqrt(1 - WGS84_E2 * sin_lat_sq); // 卯酉圈曲率半径（纬线方向）
//
//    *x = (N + h) * cos_lat * cos_lon;
//    *y = (N + h) * cos_lat * sin_lon;
//    *z = (N * (1 - WGS84_E2) + h) * sin_lat;
//}
//
///**
// * 地心相对向量转ENU坐标系（东、北、天）
// */
//void ecef_to_enu(double lat, double lon, double dx, double dy, double dz,
//    double* de, double* dn, double* du) {
//    double lat_rad = DEG_TO_RAD(lat);
//    double lon_rad = DEG_TO_RAD(lon);
//
//    double cos_lat = cos(lat_rad);
//    double sin_lat = sin(lat_rad);
//    double cos_lon = cos(lon_rad);
//    double sin_lon = sin(lon_rad);
//
//    *de = -sin_lon * dx + cos_lon * dy;
//    *dn = -sin_lat * cos_lon * dx - sin_lat * sin_lon * dy + cos_lat * dz;
//    *du = cos_lat * cos_lon * dx + cos_lat * sin_lon * dy + sin_lat * dz;
//}
//
///**
// * 计算航向角和俯仰角（0°=面垂直大地，90°=面平行大地）
// */
//void enu_to_angles(double de, double dn, double du, double* azimuth, double* elevation) {
//    double horizontal_dist = sqrt(de * de + dn * dn);
//    double slant_range = sqrt(horizontal_dist * horizontal_dist + du * du);
//
//    // 航向角
//    if (horizontal_dist < 1e-12) {
//        *azimuth = 0.0;
//    }
//    else {
//        *azimuth = RAD_TO_DEG(atan2(de, dn));
//        if (*azimuth < 0) *azimuth += 360.0;
//    }
//
//    // 俯仰角
//    if (slant_range < 1e-12) {
//        *elevation = 0.0;
//    }
//    else {
//        double du_abs = fabs(du);
//        *elevation = RAD_TO_DEG(asin(du_abs / slant_range));
//        *elevation = (*elevation < 0) ? 0.0 : (*elevation > 90.0 ? 90.0 : *elevation);
//    }
//}
//
///**
// * 计算子午线曲率半径（经线方向，单位：米）
// * @param lat 纬度（度）
// * @return 该纬度处的子午线曲率半径
// */
//double meridian_radius(double lat) {
//    double lat_rad = DEG_TO_RAD(lat);
//    double sin_lat = sin(lat_rad);
//    double sin_lat_sq = sin_lat * sin_lat;
//    double denominator = pow(1 - WGS84_E2 * sin_lat_sq, 1.5);
//    return WGS84_A * (1 - WGS84_E2) / denominator;
//}
//
///**
// * 计算A、B两点的经线距离（南北方向弧长，单位：米）
// * 基于纬度差和平均纬度的子午线半径
// */
//double calculate_meridian_distance(double lat_a, double lat_b) {
//    double d_lat_rad = fabs(DEG_TO_RAD(lat_a - lat_b)); // 纬度差（弧度，取绝对值）
//    double avg_lat = (lat_a + lat_b) / 2.0; // 平均纬度
//    double M = meridian_radius(avg_lat); // 平均纬度处的子午线半径
//    return d_lat_rad * M; // 距离=纬度差×子午线半径
//}
//
///**
// * 计算A、B两点的纬线距离（东西方向弧长，单位：米）
// * 基于经度差和平均纬度的纬线半径
// */
//double calculate_parallel_distance(double lat_a, double lon_a, double lat_b, double lon_b) {
//    double d_lon_rad = fabs(DEG_TO_RAD(lon_a - lon_b)); // 经度差（弧度，取绝对值）
//    double avg_lat = (lat_a + lat_b) / 2.0; // 平均纬度
//    double avg_lat_rad = DEG_TO_RAD(avg_lat);
//    double sin_lat_sq = sin(avg_lat_rad) * sin(avg_lat_rad);
//    double N = WGS84_A / sqrt(1 - WGS84_E2 * sin_lat_sq); // 卯酉圈半径
//    double parallel_radius = N * cos(avg_lat_rad); // 纬线半径=卯酉圈半径×cos(纬度)
//    return d_lon_rad * parallel_radius; // 距离=经度差×纬线半径
//}
//
///**
// * 计算A、B两点的指向距离（空间直线距离，单位：米）
// */
//double calculate_line_of_sight_distance(double x_a, double y_a, double z_a,
//    double x_b, double y_b, double z_b) {
//    double dx = x_a - x_b;
//    double dy = y_a - y_b;
//    double dz = z_a - z_b;
//    return sqrt(dx * dx + dy * dy + dz * dz);
//}
//
///**
// * 计算从原点指向目标点的角度
// */
//void calculate_bearing(double origin_lat, double origin_lon, double origin_h,
//    double target_lat, double target_lon, double target_h,
//    double* azimuth, double* elevation) {
//    double x_origin, y_origin, z_origin;
//    double x_target, y_target, z_target;
//    geodetic_to_ecef(origin_lat, origin_lon, origin_h, &x_origin, &y_origin, &z_origin);
//    geodetic_to_ecef(target_lat, target_lon, target_h, &x_target, &y_target, &z_target);
//
//    double dx = x_target - x_origin;
//    double dy = y_target - y_origin;
//    double dz = z_target - z_origin;
//
//    double de, dn, du;
//    ecef_to_enu(origin_lat, origin_lon, dx, dy, dz, &de, &dn, &du);
//
//    enu_to_angles(de, dn, du, azimuth, elevation);
//}
//
//int main() {
//    while (1)
//    {
//        double lat_a, lon_a, h_a;  // A点
//        double lat_b, lon_b, h_b;  // B点
//
//        printf("请输入A点坐标（纬度(度) 经度(度) 高度(米)，空格分隔）：");
//        if (scanf_s("%lf %lf %lf", &lat_a, &lon_a, &h_a) != 3) {
//            printf("输入错误：请输入三个有效的数值！\n");
//            return 1;
//        }
//
//        printf("请输入B点坐标（纬度(度) 经度(度) 高度(米)，空格分隔）：");
//        if (scanf_s("%lf %lf %lf", &lat_b, &lon_b, &h_b) != 3) {
//            printf("输入错误：请输入三个有效的数值！\n");
//            return 1;
//        }
//
//        if (h_a <= h_b) {
//            printf("警告：A点高度(%.6f米)未高于B点(%.6f米)，可能影响俯仰角结果！\n", h_a, h_b);
//        }
//
//        // 转换A、B到ECEF坐标（用于距离计算）
//        double x_a, y_a, z_a;
//        double x_b, y_b, z_b;
//        geodetic_to_ecef(lat_a, lon_a, h_a, &x_a, &y_a, &z_a);
//        geodetic_to_ecef(lat_b, lon_b, h_b, &x_b, &y_b, &z_b);
//
//        // 计算距离
//        double meridian_dist = calculate_meridian_distance(lat_a, lat_b); // 经线距离（南北）
//        double parallel_dist = calculate_parallel_distance(lat_a, lon_a, lat_b, lon_b); // 纬线距离（东西）
//        double los_dist = calculate_line_of_sight_distance(x_a, y_a, z_a, x_b, y_b, z_b); // 指向距离
//
//        // 计算角度
//        double az_b2a, el_b2a;  // B→A
//        double az_a2b, el_a2b;  // A→B
//        calculate_bearing(lat_b, lon_b, h_b, lat_a, lon_a, h_a, &az_b2a, &el_b2a);
//        calculate_bearing(lat_a, lon_a, h_a, lat_b, lon_b, h_b, &az_a2b, &el_a2b);
//
//        // 输出结果
//        printf("\n===== 距离计算结果 =====");
//        printf("\n经线距离（南北方向弧长）：%.6f 米", meridian_dist);
//        printf("\n纬线距离（东西方向弧长）：%.6f 米", parallel_dist);
//        printf("\n指向距离（空间直线距离）：%.6f 米", los_dist);
//
//        printf("\n\n===== 角度计算结果 =====");
//        printf("\nB点指向A点：");
//        printf("\n  航向角：%.6f°（正北为0°，顺时针递增）", az_b2a);
//        printf("\n  俯仰角：%.6f°（0°=面垂直大地，90°=面平行大地）", el_b2a);
//
//        printf("\n\nA点指向B点：");
//        printf("\n  航向角：%.6f°（正北为0°，顺时针递增）", az_a2b);
//        printf("\n  俯仰角：%.6f°（0°=面垂直大地，90°=面平行大地）", el_a2b);
//        printf("\n========================\n");
//    }
//    return 0;
//}