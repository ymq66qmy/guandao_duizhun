#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

// WGS84参数与高精度PI
#define PI 3.14159265358979323846264338327950288419716939937510
#define WGS84_A 6378137.0
#define WGS84_F (1.0 / 298.257223563)
#define WGS84_E2 (2 * WGS84_F - WGS84_F * WGS84_F)

// 角度-弧度转换
#define DEG_TO_RAD(deg) ((deg) * PI / 180.0)
#define RAD_TO_DEG(rad) ((rad) * 180.0 / PI)

/**
 * 经纬高转地心直角坐标（ECEF）
 */
void geodetic_to_ecef(double lat, double lon, double h, double* x, double* y, double* z) {
    double lat_rad = DEG_TO_RAD(lat);
    double lon_rad = DEG_TO_RAD(lon);

    double cos_lat = cos(lat_rad);
    double sin_lat = sin(lat_rad);
    double cos_lon = cos(lon_rad);
    double sin_lon = sin(lon_rad);

    double sin_lat_sq = sin_lat * sin_lat;
    double N = WGS84_A / sqrt(1 - WGS84_E2 * sin_lat_sq);

    *x = (N + h) * cos_lat * cos_lon;
    *y = (N + h) * cos_lat * sin_lon;
    *z = (N * (1 - WGS84_E2) + h) * sin_lat;
}

/**
 * 地心相对向量转ENU坐标系（东、北、天）
 */
void ecef_to_enu(double lat, double lon, double dx, double dy, double dz,
    double* de, double* dn, double* du) {
    double lat_rad = DEG_TO_RAD(lat);
    double lon_rad = DEG_TO_RAD(lon);

    double cos_lat = cos(lat_rad);
    double sin_lat = sin(lat_rad);
    double cos_lon = cos(lon_rad);
    double sin_lon = sin(lon_rad);

    *de = -sin_lon * dx + cos_lon * dy;
    *dn = -sin_lat * cos_lon * dx - sin_lat * sin_lon * dy + cos_lat * dz;
    *du = cos_lat * cos_lon * dx + cos_lat * sin_lon * dy + sin_lat * dz;
}

/**
 * 俯仰角计算：0°（面垂直大地，水平瞄准），90°（面平行大地，垂直向上瞄准）
 */
void enu_to_angles(double de, double dn, double du, double* azimuth, double* elevation) {
    double horizontal_dist = sqrt(de * de + dn * dn); // 水平距离（东-北平面）
    double slant_range = sqrt(horizontal_dist * horizontal_dist + du * du); // 直线距离

    // 航向角（水平方向角度）：水平距离为0时无意义，设为0°
    if (horizontal_dist < 1e-12) {
        *azimuth = 0.0;
    }
    else {
        *azimuth = RAD_TO_DEG(atan2(de, dn)); // 东向/北向的反正切（正北0°，顺时针）
        if (*azimuth < 0) *azimuth += 360.0;
    }

    // 俯仰角：与水平方向的夹角（0°水平，90°垂直向上）
    if (slant_range < 1e-12) {
        *elevation = 0.0; // 同一点时默认为0°
    }
    else {
        // 取天向分量绝对值（确保俯仰角为0°~90°，仅反映转动角度）
        double du_abs = fabs(du);
        *elevation = RAD_TO_DEG(asin(du_abs / slant_range));
        // 强制限制范围（浮点误差防护）
        if (*elevation < 0.0) *elevation = 0.0;
        if (*elevation > 90.0) *elevation = 90.0;
    }
}

/**
 * 计算从原点指向目标点的角度
 */
void calculate_bearing(double origin_lat, double origin_lon, double origin_h,
    double target_lat, double target_lon, double target_h,
    double* azimuth, double* elevation) {
    double x_origin, y_origin, z_origin;
    double x_target, y_target, z_target;
    geodetic_to_ecef(origin_lat, origin_lon, origin_h, &x_origin, &y_origin, &z_origin);
    geodetic_to_ecef(target_lat, target_lon, target_h, &x_target, &y_target, &z_target);

    double dx = x_target - x_origin;
    double dy = y_target - y_origin;
    double dz = z_target - z_origin;

    double de, dn, du;
    ecef_to_enu(origin_lat, origin_lon, dx, dy, dz, &de, &dn, &du);

    enu_to_angles(de, dn, du, azimuth, elevation);
}

int main() {
    while (1)
    {
        double lat_a, lon_a, h_a;  // A点（始终高于B点）
        double lat_b, lon_b, h_b;  // B点

        printf("请输入A点坐标（纬度(度) 经度(度) 高度(米)，空格分隔）：");
        if (scanf_s("%lf %lf %lf", &lat_a, &lon_a, &h_a) != 3) {
            printf("输入错误：请输入三个有效的数值！\n");
            return 1;
        }

        printf("请输入B点坐标（纬度(度) 经度(度) 高度(米)，空格分隔）：");
        if (scanf_s("%lf %lf %lf", &lat_b, &lon_b, &h_b) != 3) {
            printf("输入错误：请输入三个有效的数值！\n");
            return 1;
        }

        if (h_a <= h_b) {
            printf("警告：A点高度(%.6f米)未高于B点(%.6f米)，可能影响结果！\n", h_a, h_b);
        }

        // 计算角度
        double az_b2a, el_b2a;  // B→A
        double az_a2b, el_a2b;  // A→B
        calculate_bearing(lat_b, lon_b, h_b, lat_a, lon_a, h_a, &az_b2a, &el_b2a);
        calculate_bearing(lat_a, lon_a, h_a, lat_b, lon_b, h_b, &az_a2b, &el_a2b);

        // 输出结果（明确俯仰角定义）
        printf("\n===== 角度计算结果 =====");
        printf("\nB点指向A点：");
        printf("\n  航向角（方位角）：%.6f°（正北为0°，顺时针递增）", az_b2a);
        printf("\n  俯仰角：%.6f°（0°=面垂直大地，90°=面平行大地）", el_b2a);

        printf("\n\nA点指向B点：");
        printf("\n  航向角（方位角）：%.6f°（正北为0°，顺时针递增）", az_a2b);
        printf("\n  俯仰角：%.6f°（0°=面垂直大地，90°=面平行大地）", el_a2b);
        printf("\n========================\n");
    }
    return 0;
}