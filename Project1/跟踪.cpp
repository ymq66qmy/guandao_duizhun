//#include <math.h>
//#include <stdio.h>
//#include <stdlib.h>
//#include <time.h>
//
//// 常量定义
//#define PI              3.14159265358979323846
//#define EARTH_RADIUS    6378137.0  // 地球半径（米）
//#define SAMPLE_FREQ     10         // 采样频率（Hz）
//#define SAMPLE_INTERVAL 0.1        // 采样间隔（秒）
//#define ANGLE_THRESHOLD 0.05       // 角度调整阈值（°）
//#define SCAN_RANGE      0.5        // 信号修正扫描范围（°）
//#define SIGNAL_THRESHOLD 0.9       // 信号强度阈值（相对于峰值）
//#define MAX_PITCH_RATE  0.5        // 俯仰角最大变化率（°/0.1s）
//#define MAX_ROLL        2.0        // 最大横滚角（°）
//#define MAX_HEADING_RATE 0.3       // 航向角最大变化率（°/0.1s）
//
//// 经纬度结构体（单位：度）
//typedef struct {
//    double lat;  // 纬度（北纬为正）
//    double lon;  // 经度（东经为正）
//} LatLon;
//
//// 角度结构体（单位：度）
//typedef struct {
//    double az;   // 方位角（0~360°）
//    double el;   // 俯仰角（0~90°）
//} Angle;
//
//// 车辆姿态结构体（大地坐标系，单位：度）
//typedef struct {
//    double heading;  // 航向角（正北为0°，顺时针增加，0~360°）
//    double pitch;    // 俯仰角（抬头为正，与高度变化关联，-10~10°）
//    double roll;     // 横滚角（右倾为正，-MAX_ROLL~MAX_ROLL）
//} Attitude;
//
//// 车辆与信标状态
//typedef struct {
//    // 信标参数（固定）
//    LatLon beacon;               // 信标经纬度
//    double beacon_h;             // 信标高度（米，相对地面）
//
//    // 初始状态（对准后记录）
//    LatLon vehicle_init;         // 车辆初始位置
//    double vehicle_init_h;       // 车辆初始高度（米，相对地面）
//    Angle encoder_init;          // 转台初始角度（编码器值）
//    Attitude attitude_init;      // 初始姿态（大地坐标系）
//    double D0;                   // 初始水平距离（米）
//    double signal_peak;          // 初始信号峰值（V）
//    double rel_h0;               // 初始相对高度差（信标高度 - 车辆初始高度）
//
//    // 当前状态
//    LatLon vehicle_current;      // 车辆当前位置（惯导输出）
//    double vehicle_current_h;    // 车辆当前高度（米，惯导输出）
//    Attitude attitude_current;   // 当前姿态（大地坐标系，惯导输出）
//    Angle encoder_current;       // 转台当前角度（编码器值）
//    double signal_current;       // 当前信号强度（V）
//    double D;                    // 当前水平距离（米）
//    double delta_L;              // 横向偏移量（米）
//    double theta_z;              // 车辆绕Z轴旋转角（°，右转为正）
//    double rel_h;                // 当前相对高度差（信标高度 - 车辆当前高度）
//    Angle target;                // 目标角度
//    // 新增：用于计算俯仰角的高度变化率
//    double h_prev;               // 上一时刻高度（米）
//} TrackState;
//
//// 全局状态变量
//TrackState state;
//
//// 函数声明
//double haversine_distance(LatLon a, LatLon b);
//void track_init(LatLon beacon, double beacon_h, LatLon vehicle_init, double vehicle_init_h,
//    Angle encoder_init, Attitude attitude_init, double signal_peak);
//void data_collect(LatLon vehicle_pos, double vehicle_h, Attitude attitude, Angle encoder, double signal);
//double bearing(LatLon a, LatLon b);
//void calc_delta_L();
//void calc_theta_z();
//void calc_target_angle();
//void drive_rotator();
//double simulate_signal(double az, double el);
//void signal_correction();
//void normalize_angle(double* angle, double min, double max);  // 角度归一化工具函数
//
//// 计算两点水平距离（米）
//double haversine_distance(LatLon a, LatLon b) {
//    double lat1 = a.lat * PI / 180.0, lon1 = a.lon * PI / 180.0;
//    double lat2 = b.lat * PI / 180.0, lon2 = b.lon * PI / 180.0;
//    double dlat = lat2 - lat1, dlon = lon2 - lon1;
//    double a_haver = sin(dlat / 2) * sin(dlat / 2) + cos(lat1) * cos(lat2) * sin(dlon / 2) * sin(dlon / 2);
//    return EARTH_RADIUS * 2 * atan2(sqrt(a_haver), sqrt(1 - a_haver));
//}
//
//// 角度归一化工具函数（限制在[min, max]范围）
//void normalize_angle(double* angle, double min, double max) {
//    while (*angle < min) *angle += (max - min);
//    while (*angle > max) *angle -= (max - min);
//}
//
//// 初始化跟踪状态
//void track_init(LatLon beacon, double beacon_h, LatLon vehicle_init, double vehicle_init_h,
//    Angle encoder_init, Attitude attitude_init, double signal_peak) {
//    // 信标参数初始化
//    state.beacon = beacon;
//    state.beacon_h = beacon_h;
//
//    // 车辆初始状态初始化
//    state.vehicle_init = vehicle_init;
//    state.vehicle_init_h = vehicle_init_h;
//    state.h_prev = vehicle_init_h;  // 初始化上一时刻高度
//    state.rel_h0 = beacon_h - vehicle_init_h;
//
//    // 姿态初始化
//    state.attitude_init = attitude_init;
//    state.attitude_current = attitude_init;
//
//    // 转台与信号初始化
//    state.encoder_init = encoder_init;
//    state.signal_peak = signal_peak;
//    state.D0 = haversine_distance(vehicle_init, beacon);
//
//    // 当前状态初始化为初始状态
//    state.vehicle_current = vehicle_init;
//    state.vehicle_current_h = vehicle_init_h;
//    state.rel_h = state.rel_h0;
//    state.encoder_current = encoder_init;
//    state.D = state.D0;
//    state.target = encoder_init;
//}
//
//// 采集传感器数据（含姿态处理）
//void data_collect(LatLon vehicle_pos, double vehicle_h, Attitude attitude, Angle encoder, double signal) {
//    // 车辆位置滤波（5点滑动平均）
//    static LatLon pos_buf[5];
//    static int buf_idx = 0;
//    static int is_first = 1;
//    if (is_first) {
//        for (int i = 0; i < 5; i++) pos_buf[i] = state.vehicle_init;
//        is_first = 0;
//    }
//    pos_buf[buf_idx] = vehicle_pos;
//    buf_idx = (buf_idx + 1) % 5;
//
//    state.vehicle_current.lat = 0.0;
//    state.vehicle_current.lon = 0.0;
//    for (int i = 0; i < 5; i++) {
//        state.vehicle_current.lat += pos_buf[i].lat;
//        state.vehicle_current.lon += pos_buf[i].lon;
//    }
//    state.vehicle_current.lat /= 5;
//    state.vehicle_current.lon /= 5;
//
//    // 车辆高度滤波与俯仰角关联（核心：根据高度变化计算俯仰角）
//    static double h_buf[5];
//    static int h_idx = 0;
//    static int h_first = 1;
//    if (h_first) {
//        for (int i = 0; i < 5; i++) h_buf[i] = state.vehicle_init_h;
//        h_first = 0;
//    }
//    h_buf[h_idx] = vehicle_h;
//    h_idx = (h_idx + 1) % 5;
//
//    state.vehicle_current_h = 0.0;
//    for (int i = 0; i < 5; i++) state.vehicle_current_h += h_buf[i];
//    state.vehicle_current_h /= 5;
//    state.rel_h = state.beacon_h - state.vehicle_current_h;
//
//    // 计算高度变化率（米/0.1s），转换为俯仰角（高度上升→抬头→正俯仰）
//    double h_rate = (state.vehicle_current_h - state.h_prev) / SAMPLE_INTERVAL;  // 米/秒
//    state.attitude_current.pitch = h_rate * 2.0;  // 转换系数：1m/s ≈ 2°俯仰角
//    // 限制俯仰角范围（避免过大）
//    if (state.attitude_current.pitch > MAX_PITCH_RATE) state.attitude_current.pitch = MAX_PITCH_RATE;
//    if (state.attitude_current.pitch < -MAX_PITCH_RATE) state.attitude_current.pitch = -MAX_PITCH_RATE;
//    state.h_prev = state.vehicle_current_h;  // 更新上一时刻高度
//
//    // 航向角与横滚角滤波（平滑变化）
//    static Attitude att_buf[5];
//    static int att_idx = 0;
//    static int att_first = 1;
//    if (att_first) {
//        for (int i = 0; i < 5; i++) att_buf[i] = state.attitude_init;
//        att_first = 0;
//    }
//    att_buf[att_idx] = attitude;
//    att_idx = (att_idx + 1) % 5;
//
//    state.attitude_current.heading = 0.0;
//    state.attitude_current.roll = 0.0;
//    for (int i = 0; i < 5; i++) {
//        state.attitude_current.heading += att_buf[i].heading;
//        state.attitude_current.roll += att_buf[i].roll;
//    }
//    state.attitude_current.heading /= 5;
//    state.attitude_current.roll /= 5;
//    normalize_angle(&state.attitude_current.heading, 0.0, 360.0);  // 归一化航向角
//
//    // 编码器和信号采集
//    state.encoder_current = encoder;
//    static double signal_filtered = 0.0;
//    signal_filtered = 0.8 * signal_filtered + 0.2 * signal;
//    state.signal_current = signal_filtered;
//}
//
//// 计算两点间方位角（从a到b，°）
//double bearing(LatLon a, LatLon b) {
//    double lat1 = a.lat * PI / 180.0, lon1 = a.lon * PI / 180.0;
//    double lat2 = b.lat * PI / 180.0, lon2 = b.lon * PI / 180.0;
//    double dlon = lon2 - lon1;
//    double y = sin(dlon) * cos(lat2);
//    double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(dlon);
//    double brng = atan2(y, x) * 180.0 / PI;
//    return fmod(brng + 360.0, 360.0);
//}
//
//// 计算横向偏移量ΔL（米）
//void calc_delta_L() {
//    double lon0 = state.beacon.lon - state.vehicle_init.lon;
//    double lat0 = state.beacon.lat - state.vehicle_init.lat;
//    double dlon = state.vehicle_current.lon - state.vehicle_init.lon;
//    double dlat = state.vehicle_current.lat - state.vehicle_init.lat;
//    state.delta_L = fabs(dlon * lat0 - dlat * lon0) / sqrt(lon0 * lon0 + lat0 * lat0) * 111319;
//}
//
//// 计算车辆绕Z轴旋转角θ_z（°，右转为正，归一化修正）
//void calc_theta_z() {
//    double az_adjust = state.encoder_current.az - state.encoder_init.az;
//    double az_init = bearing(state.vehicle_init, state.beacon);
//    double az_current = bearing(state.vehicle_current, state.beacon);
//
//    // 方位角变化量归一化到[-180, 180]
//    double delta_az_measure = az_current - az_init;
//    normalize_angle(&delta_az_measure, -180.0, 180.0);
//
//    state.theta_z = -az_adjust + delta_az_measure;
//    normalize_angle(&state.theta_z, -180.0, 180.0);  // 旋转角归一化
//}
//
//// 计算目标角度（平滑变化）
//void calc_target_angle() {
//    state.D = round(haversine_distance(state.vehicle_current, state.beacon) * 1000) / 1000;
//
//    // 俯仰角计算（平滑限制）
//    state.rel_h = round((state.beacon_h - state.vehicle_current_h) * 1000) / 1000;
//    double new_el = (state.rel_h <= 0) ? 0.0 : atan2(state.rel_h, state.D) * 180.0 / PI;
//    double delta_el = new_el - state.target.el;
//    if (delta_el > 0.5) state.target.el += 0.5;
//    else if (delta_el < -0.5) state.target.el -= 0.5;
//    else state.target.el = new_el;
//
//    // 方位角计算
//    double delta_az_tangent = atan2(state.delta_L, state.D) * 180.0 / PI;
//    double delta_az_rotate = -state.theta_z;
//    state.target.az = state.encoder_init.az + delta_az_tangent + delta_az_rotate;
//    normalize_angle(&state.target.az, 0.0, 360.0);
//}
//
//// 驱动转台到目标角度
//void drive_rotator() {
//    if (fabs(state.encoder_current.az - state.target.az) > ANGLE_THRESHOLD) {
//        state.encoder_current.az += (state.target.az > state.encoder_current.az) ? 0.1 : -0.1;
//        normalize_angle(&state.encoder_current.az, 0.0, 360.0);
//    }
//    if (fabs(state.encoder_current.el - state.target.el) > ANGLE_THRESHOLD) {
//        state.encoder_current.el += (state.target.el > state.encoder_current.el) ? 0.1 : -0.1;
//        if (state.encoder_current.el < 0) state.encoder_current.el = 0;
//        if (state.encoder_current.el > 90) state.encoder_current.el = 90;
//    }
//}
//
//// 模拟信号采样
//double simulate_signal(double az, double el) {
//    double err_az = fabs(az - state.target.az);
//    double err_el = fabs(el - state.target.el);
//    return state.signal_peak * exp(-(err_az * err_az + err_el * err_el) / 0.1) + (rand() % 100) * 0.01 - 0.5;
//}
//
//// 信号反馈修正
//void signal_correction() {
//    if (state.signal_current < SIGNAL_THRESHOLD * state.signal_peak) {
//        double max_az = 0.0, best_az = state.target.az;
//        for (double az = state.target.az - SCAN_RANGE; az <= state.target.az + SCAN_RANGE; az += 0.2) {
//            double s = simulate_signal(az, state.target.el);
//            if (s > max_az) { max_az = s; best_az = az; }
//        }
//        double max_el = 0.0, best_el = state.target.el;
//        for (double el = state.target.el - SCAN_RANGE; el <= state.target.el + SCAN_RANGE; el += 0.2) {
//            double s = simulate_signal(state.target.az, el);
//            if (s > max_el) { max_el = s; best_el = el; }
//        }
//        state.target.az = best_az;
//        state.target.el = best_el;
//        state.encoder_init.az = best_az;
//        state.encoder_init.el = best_el;
//        state.signal_peak = fmax(max_az, max_el);
//    }
//}
//
//// 主函数（模拟+打印）
//int main() {
//    srand((unsigned int)time(NULL));
//
//    // 初始化参数
//    LatLon beacon = { 39.908700, 116.397500 };    // 信标经纬度
//    double beacon_h = 100.0;                    // 信标高度100米
//    LatLon vehicle_init = { 39.907700, 116.397500 };  // 车辆初始位置（距信标~111米）
//    double vehicle_init_h = 50.0;               // 车辆初始高度50米
//    Angle encoder_init = { 180.0, 2.86 };         // 初始编码器角度
//    Attitude attitude_init = {                  //车辆 初始姿态，与转台无关
//        .heading = 90.0,  // 初始航向角90°（朝东）//实际使用时车辆的航向可以通过惯导值编码器值，以及安装角度差计算出来
//        .pitch = 0.0,     // 初始水平//默认水平无俯仰
//        .roll = 0.0       // 初始无横滚//默认水平无横滚
//    };
//    double signal_peak = 5.0;                   // 初始信号峰值
//
//    track_init(beacon, beacon_h, vehicle_init, vehicle_init_h, encoder_init, attitude_init, signal_peak);
//
//    // 模拟车辆运动（100次采样=10秒）
//    for (int i = 0; i < 100; i++) {
//        printf("\n===== 第%d次采样（%.1fs） =====\n", i + 1, i * SAMPLE_INTERVAL);
//
//        // 1. 模拟车辆位置（缓慢移动）
//        LatLon vehicle_current = {
//            vehicle_init.lat + 0.0000005 * i,  // 北移：~0.055m/0.1s
//            vehicle_init.lon + 0.000001 * i    // 东移：~0.11m/0.1s
//        };
//
//        // 2. 模拟车辆高度（与俯仰角关联：先降后升）
//        double vehicle_h;
//        if (i < 50) {
//            vehicle_h = vehicle_init_h - 0.01 * i;  // 下降：0.01m/0.1s → 俯仰角负向
//        }
//        else {
//            vehicle_h = vehicle_init_h - 0.5 + 0.01 * (i - 50);  // 上升：0.01m/0.1s → 俯仰角正向
//        }
//
//        // 3. 模拟姿态（航向角缓慢右转，横滚角小幅度变化）
//        // 这里指车辆的姿态变化，注意车辆的横滚其实就是惯导的横滚与初始安装时横滚的偏差
//        // （安装好后惯导显示横滚是多少偏差就是多少偏差，为固有偏差与路面及车辆姿态无关。）
//        Attitude attitude_sim = {
//            .heading = attitude_init.heading + MAX_HEADING_RATE * i,  // 缓慢右转
//            .pitch = 0.0,  // 由高度变化动态计算，这里仅为占位
//            .roll = (rand() % 100) * 0.01 * MAX_ROLL * 2 - MAX_ROLL  // 随机小幅度横滚
//        };
//        normalize_angle(&attitude_sim.heading, 0.0, 360.0);
//
//        // 4. 模拟编码器和信号
//        Angle encoder = state.encoder_current;
//        double signal = simulate_signal(encoder.az, encoder.el);
//
//        // 5. 数据采集与计算
//        data_collect(vehicle_current, vehicle_h, attitude_sim, encoder, signal);
//        calc_delta_L();
//        calc_theta_z();
//        calc_target_angle();
//
//        // 6. 打印信息（含惯导姿态）
//        printf("1. 当前编码器值：\n");
//        printf("   方位角：%.2f°，俯仰角：%.2f°\n",
//            state.encoder_current.az, state.encoder_current.el);
//
//        printf("2. 当前惯导数据：\n");
//        printf("   纬度：%.6f°，经度：%.6f°，高度：%.2fm\n",
//            state.vehicle_current.lat, state.vehicle_current.lon, state.vehicle_current_h);
//        printf("   姿态（大地坐标系）：\n");
//        printf("   航向角：%.2f°（正北为0°，顺时针增加）\n", state.attitude_current.heading);
//        printf("   俯仰角：%.2f°（抬头为正，与高度变化关联）\n", state.attitude_current.pitch);
//        printf("   横滚角：%.2f°（右倾为正）\n", state.attitude_current.roll);
//
//        double delta_lat = state.vehicle_current.lat - state.vehicle_init.lat;
//        double delta_lon = state.vehicle_current.lon - state.vehicle_init.lon;
//        double vehicle_displacement = haversine_distance(state.vehicle_current, state.vehicle_init);
//        printf("3. 车辆状态：\n");
//        printf("   大地坐标系平移：纬度变化%.6f°（北为正），经度变化%.6f°（东为正）\n", delta_lat, delta_lon);
//        printf("   自身位移量：%.2fm（相对初始位置）\n", vehicle_displacement);
//        printf("   绕自身Z轴转动量：%.2f°（右转为正）\n", state.theta_z);
//
//        double delta_radial = state.D - state.D0;
//        printf("4. 运动分解状态：\n");
//        printf("   径向位移：%.2fm（远离信标为正）\n", delta_radial);
//        printf("   横向偏移量：%.2fm（右偏为正）\n", state.delta_L);
//
//        double delta_az_need = state.target.az - state.encoder_current.az;
//        double delta_el_need = state.target.el - state.encoder_current.el;
//        normalize_angle(&delta_az_need, -180.0, 180.0);
//        printf("5. 转台需转动量：\n");
//        printf("   方位角需转：%.2f°（顺时针为正）\n", delta_az_need);
//        printf("   俯仰角需转：%.2f°（向上为正）\n", delta_el_need);
//
//        // 7. 转台控制与修正
//        //drive_rotator();
//        // 仅当转台已到达目标位置（偏差小于阈值），且每10次采样时执行修正
//        if (i % 10 == 0 &&
//            fabs(delta_az_need) <= ANGLE_THRESHOLD &&
//            fabs(delta_el_need) <= ANGLE_THRESHOLD) {
//            signal_correction();
//        }
//    }
//
//    return 0;
//}