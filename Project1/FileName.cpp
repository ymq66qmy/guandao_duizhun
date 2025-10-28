//#include <stdio.h>
//#include <stdlib.h>
//#include <math.h>
//#include <windows.h>
//#include <stdint.h>
//#include <time.h>
//
//// -------------------------- 全局参数与状态（算法核心，无模拟依赖）--------------------------
//typedef struct {
//    float az_min, az_max;    // 方位角范围
//    float el_min, el_max;    // 俯仰角范围
//    float target_center_az;  // 局部扫描中心方位角
//    float target_center_el;  // 局部扫描中心俯仰角
//    float local_scan_radius; // 局部扫描半径
//    float init_step;         // 初始步长
//    float min_step;          // 最小步长
//    float step_scale;        // 步长缩放比例
//    float volt_threshold;    // 迭代终止阈值
//    float volt_fluct_thresh; // 电压波动阈值
//    uint8_t max_iterations;  // 最大迭代次数
//    uint32_t sample_delay_ms;// 采样延迟(ms)
//    uint8_t filter_window;   // 滤波窗口大小
//} Params;
//
//typedef struct {
//    float current_az;        // 当前方位角(°)
//    float current_el;        // 当前俯仰角(°)
//    float current_volt;      // 当前电压(V)
//    float last_volt;         // 上次电压(V)
//    float max_volt;          // 历史最大电压(V)
//    float step;              // 当前步长(°)
//    uint8_t iter_count;      // 迭代次数
//    float next_az;           // 下一次目标方位角(°)
//    float next_el;           // 下一次目标俯仰角(°)
//    uint8_t is_complete;     // 是否完成(0-未完成,1-完成)
//} AntennaState;
//
//typedef struct {
//    float d_az;  // 方位角偏移
//    float d_el;  // 俯仰角偏移
//} Direction;
//
//static Params g_params;
//static AntennaState g_antenna;
//static Direction g_directions[8];
//
//// -------------------------- 算法核心函数（通用，无模拟依赖）--------------------------
//static void init_directions(float init_step) {
//    g_directions[0] = { 0, init_step };                  // 上
//    g_directions[1] = { 0, -init_step };                 // 下
//    g_directions[2] = { init_step, 0 };                  // 右
//    g_directions[3] = { -init_step, 0 };                 // 左
//    g_directions[4] = { init_step, init_step };          // 右上
//    g_directions[5] = { init_step, -init_step };         // 右下
//    g_directions[6] = { -init_step, init_step };         // 左上
//    g_directions[7] = { -init_step, -init_step };        // 左下
//}
//
//void hill_climb_init(
//    float az_min, float az_max, float el_min, float el_max,
//    float target_center_az, float target_center_el, float local_scan_radius,
//    float init_step, float min_step, float step_scale,
//    float volt_threshold, float volt_fluct_thresh, uint8_t max_iterations,
//    uint32_t sample_delay_ms, uint8_t filter_window
//) {
//    g_params.az_min = az_min;
//    g_params.az_max = az_max;
//    g_params.el_min = el_min;
//    g_params.el_max = el_max;
//    g_params.target_center_az = target_center_az;
//    g_params.target_center_el = target_center_el;
//    g_params.local_scan_radius = local_scan_radius;
//    g_params.init_step = init_step;
//    g_params.min_step = min_step;
//    g_params.step_scale = step_scale;
//    g_params.volt_threshold = volt_threshold;
//    g_params.volt_fluct_thresh = volt_fluct_thresh;
//    g_params.max_iterations = max_iterations;
//    g_params.sample_delay_ms = sample_delay_ms;
//    g_params.filter_window = filter_window;
//
//    init_directions(init_step);
//
//    g_antenna.current_az = target_center_az;
//    g_antenna.current_el = target_center_el;
//    g_antenna.current_volt = 0.0f;
//    g_antenna.last_volt = 0.0f;
//    g_antenna.max_volt = 0.0f;
//    g_antenna.step = init_step;
//    g_antenna.iter_count = 0;
//    g_antenna.next_az = target_center_az;
//    g_antenna.next_el = target_center_el;
//    g_antenna.is_complete = 0;
//}
//
//static void calc_target_angle(float* target_az, float* target_el) {
//    float dist_az = fabs(*target_az - g_params.target_center_az);
//    float dist_el = fabs(*target_el - g_params.target_center_el);
//    if (dist_az > g_params.local_scan_radius) {
//        *target_az = (g_params.target_center_az - *target_az > 0) ?
//            (g_params.target_center_az - g_params.local_scan_radius) :
//            (g_params.target_center_az + g_params.local_scan_radius);
//    }
//    if (dist_el > g_params.local_scan_radius) {
//        *target_el = (g_params.target_center_el - *target_el > 0) ?
//            (g_params.target_center_el - g_params.local_scan_radius) :
//            (g_params.target_center_el + g_params.local_scan_radius);
//    }
//    *target_az = (*target_az < g_params.az_min) ? g_params.az_min :
//        (*target_az > g_params.az_max) ? g_params.az_max : *target_az;
//    *target_el = (*target_el < g_params.el_min) ? g_params.el_min :
//        (*target_el > g_params.el_max) ? g_params.el_max : *target_el;
//}
//
//static void calc_next_target(float (*get_voltage)(float az, float el)) {
//    uint8_t best_dir = 8;
//    float max_volt = g_antenna.current_volt;
//    float temp_az, temp_el, current_volt;
//
//    for (uint8_t i = 0; i < 8; i++) {
//        temp_az = g_antenna.current_az + g_directions[i].d_az * (g_antenna.step / g_params.init_step);
//        temp_el = g_antenna.current_el + g_directions[i].d_el * (g_antenna.step / g_params.init_step);
//        calc_target_angle(&temp_az, &temp_el);
//
//        current_volt = get_voltage(temp_az, temp_el);
//
//        if (current_volt - max_volt > g_params.volt_fluct_thresh) {
//            max_volt = current_volt;
//            best_dir = i;
//        }
//    }
//
//    if (best_dir < 8) {
//        g_antenna.next_az = g_antenna.current_az +
//            g_directions[best_dir].d_az * (g_antenna.step / g_params.init_step);
//        g_antenna.next_el = g_antenna.current_el +
//            g_directions[best_dir].d_el * (g_antenna.step / g_params.init_step);
//        calc_target_angle(&g_antenna.next_az, &g_antenna.next_el);
//        g_antenna.current_volt = max_volt;
//        if (max_volt > g_antenna.max_volt) {
//            g_antenna.max_volt = max_volt;
//        }
//    }
//    else {
//        g_antenna.step *= g_params.step_scale;
//        g_antenna.next_az = g_antenna.current_az;
//        g_antenna.next_el = g_antenna.current_el;
//    }
//
//    if (g_antenna.step <= g_params.min_step || g_antenna.iter_count >= g_params.max_iterations - 1) {
//        if (fabs(g_antenna.current_volt - g_antenna.max_volt) < g_params.volt_threshold) {
//            g_antenna.is_complete = 1;
//        }
//    }
//}
//
//// 【修复1：在峰值确认函数中打印每个网格点电压，确保过程可见】
//static void calc_peak_confirm(float (*get_voltage)(float az, float el)) {
//    float max_peak = g_antenna.current_volt;
//    float temp_az, temp_el, volt;
//    const float fine_step = 0.5f;
//
//    for (int8_t d_az = -1; d_az <= 1; d_az++) {
//        for (int8_t d_el = -1; d_el <= 1; d_el++) {
//            temp_az = g_antenna.current_az + d_az * fine_step;
//            temp_el = g_antenna.current_el + d_el * fine_step;
//            calc_target_angle(&temp_az, &temp_el);
//            volt = get_voltage(temp_az, temp_el);
//            // 新增：打印每个网格点的电压，清晰展示确认过程
//            printf("  模拟网格点(%d,%d)：Az=%.1f°, El=%.1f°, 电压=%.2fV\n",
//                d_az, d_el, temp_az, temp_el, volt);
//            if (volt > max_peak) {
//                max_peak = volt;
//                g_antenna.current_az = temp_az;
//                g_antenna.current_el = temp_el;
//            }
//        }
//    }
//    g_antenna.max_volt = max_peak;
//}
//
//// -------------------------- 实地使用模块（无任何模拟逻辑）--------------------------
//static float read_actual_voltage(float az, float el) {
//    (void)az; (void)el;
//    return 0.0f;
//}
//
//static void move_antenna(float target_az, float target_el) {
//    printf("[硬件] 移动天线至 Az=%.1f°, El=%.1f°\n", target_az, target_el);
//}
//
//int antenna_control_main() {
//    hill_climb_init(
//        0.0f, 360.0f, 0.0f, 90.0f,
//        140.0f, 55.0f, 15.0f,
//        5.0f, 0.5f, 0.2f,
//        0.1f, 0.05f, 20,
//        300, 5
//    );
//
//    printf("===== 实地天线控制初始化完成 =====\n");
//    printf("局部扫描范围：Az=%.1f±%.1f°, El=%.1f±%.1f°\n",
//        g_params.target_center_az, g_params.local_scan_radius,
//        g_params.target_center_el, g_params.local_scan_radius);
//    printf("开始搜索信标...\n");
//
//    while (1) {
//        uint8_t iter = g_antenna.iter_count;
//        printf("\n----- 第%d次迭代 -----\n", iter);
//
//        float prev_az = g_antenna.current_az;
//        float prev_el = g_antenna.current_el;
//        g_antenna.current_az = g_antenna.next_az;
//        g_antenna.current_el = g_antenna.next_el;
//        if (fabs(g_antenna.current_az - prev_az) > 0.1f || fabs(g_antenna.current_el - prev_el) > 0.1f) {
//            move_antenna(g_antenna.current_az, g_antenna.current_el);
//        }
//        else {
//            printf("已在目标角度：Az=%.1f°, El=%.1f°\n",
//                g_antenna.current_az, g_antenna.current_el);
//        }
//
//        printf("等待信号稳定（%dms）...\n", g_params.sample_delay_ms);
//        Sleep(g_params.sample_delay_ms);
//
//        float* samples = (float*)malloc(g_params.filter_window * sizeof(float));
//        if (samples == NULL) {
//            printf("内存分配失败，程序退出\n");
//            return 1;
//        }
//
//        for (uint8_t i = 0; i < g_params.filter_window; i++) {
//            samples[i] = read_actual_voltage(g_antenna.current_az, g_antenna.current_el);
//            Sleep(10);
//        }
//
//        float sum = 0.0f, min_val = 5.0f, max_val = 0.0f;
//        for (uint8_t i = 0; i < g_params.filter_window; i++) {
//            sum += samples[i];
//            if (samples[i] < min_val) min_val = samples[i];
//            if (samples[i] > max_val) max_val = samples[i];
//        }
//        sum -= min_val + max_val;
//        float filtered_volt = sum / (g_params.filter_window - 2);
//
//        float volt_diff = fabs(filtered_volt - g_antenna.last_volt);
//        if (g_antenna.last_volt != 0.0f && volt_diff < g_params.volt_fluct_thresh) {
//            printf("电压波动%.3fV（小于阈值），沿用上次值：%.2fV\n",
//                volt_diff, g_antenna.last_volt);
//            filtered_volt = g_antenna.last_volt;
//        }
//        else {
//            printf("采集电压（滤波后）：%.2fV\n", filtered_volt);
//            g_antenna.last_volt = filtered_volt;
//        }
//        g_antenna.current_volt = filtered_volt;
//
//        free(samples);
//
//        if (g_antenna.is_complete) {
//            printf("\n----- 开始峰值确认（3×3网格扫描）-----\n");
//            calc_peak_confirm(read_actual_voltage);
//            printf("峰值确认完成：最终位置 Az=%.1f°, El=%.1f°, 最大电压=%.2fV\n",
//                g_antenna.current_az, g_antenna.current_el, g_antenna.max_volt);
//            break;
//        }
//        else {
//            calc_next_target(read_actual_voltage);
//            printf("下一次目标角度：Az=%.1f°, El=%.1f°（当前步长：%.1f°）\n",
//                g_antenna.next_az, g_antenna.next_el, g_antenna.step);
//            g_antenna.iter_count++;
//        }
//    }
//
//    printf("\n===== 信标搜索完成 =====\n");
//    printf("最终锁定位置：Az=%.1f°, El=%.1f°\n",
//        g_antenna.current_az, g_antenna.current_el);
//    printf("最大信号电压：%.2fV\n", g_antenna.max_volt);
//    printf("可以启动车辆\n");
//
//    return 0;
//}
//
//// -------------------------- 模拟验证模块（修复打印，补充最后确认电压）--------------------------
//static float simulate_voltage(float az, float el, float peak_az, float peak_el) {
//    float dist_az = fabs(az - peak_az) / 360.0f;
//    float dist_el = fabs(el - peak_el) / 90.0f;
//    float dist = sqrt(dist_az * dist_az + dist_el * dist_el);
//    float base_volt = 5.0f * (1.0f - dist * 1.2f);
//    base_volt = (base_volt < 0.0f) ? 0.0f : base_volt;
//    float noise = ((float)rand() / RAND_MAX) * 0.4f - 0.2f;
//    return base_volt + noise;
//}
//
//static float get_sim_voltage(float az, float el) {
//    static const float sim_peak_az = 150.0f;
//    static const float sim_peak_el = 60.0f;
//    return simulate_voltage(az, el, sim_peak_az, sim_peak_el);
//}
//
//void simulation_run() {
//    srand((unsigned int)time(NULL));
//    printf("===== 模拟验证模式启动 =====\n");
//    printf("模拟信标位置：Az=150.0°, El=60.0°（仅用于验证）\n\n");
//
//    hill_climb_init(
//        0.0f, 360.0f, 0.0f, 90.0f,
//        140.0f, 55.0f, 15.0f,
//        5.0f, 0.5f, 0.2f,
//        0.1f, 0.05f, 20,
//        300, 5
//    );
//
//    printf("===== 算法初始化完成（模拟模式）=====\n");
//    printf("局部扫描范围：Az=%.1f±%.1f°, El=%.1f±%.1f°\n",
//        g_params.target_center_az, g_params.local_scan_radius,
//        g_params.target_center_el, g_params.local_scan_radius);
//    printf("开始模拟搜索...\n");
//
//    while (1) {
//        uint8_t iter = g_antenna.iter_count;
//        printf("\n----- 第%d次迭代（模拟）-----\n", iter);
//
//        float prev_az = g_antenna.current_az;
//        float prev_el = g_antenna.current_el;
//        g_antenna.current_az = g_antenna.next_az;
//        g_antenna.current_el = g_antenna.next_el;
//        if (fabs(g_antenna.current_az - prev_az) > 0.1f || fabs(g_antenna.current_el - prev_el) > 0.1f) {
//            printf("模拟移动：Az=%.1f° → %.1f°, El=%.1f° → %.1f°\n",
//                prev_az, g_antenna.current_az, prev_el, g_antenna.current_el);
//        }
//        else {
//            printf("已在目标角度：Az=%.1f°, El=%.1f°\n",
//                g_antenna.current_az, g_antenna.current_el);
//        }
//
//        printf("模拟等待信号稳定（%dms）...\n", g_params.sample_delay_ms);
//        Sleep(g_params.sample_delay_ms);
//
//        float* samples = (float*)malloc(g_params.filter_window * sizeof(float));
//        if (samples == NULL) {
//            printf("内存分配失败，模拟退出\n");
//            return;
//        }
//
//        for (uint8_t i = 0; i < g_params.filter_window; i++) {
//            samples[i] = get_sim_voltage(g_antenna.current_az, g_antenna.current_el);
//            Sleep(10);
//        }
//
//        float sum = 0.0f, min_val = 5.0f, max_val = 0.0f;
//        for (uint8_t i = 0; i < g_params.filter_window; i++) {
//            sum += samples[i];
//            if (samples[i] < min_val) min_val = samples[i];
//            if (samples[i] > max_val) max_val = samples[i];
//        }
//        sum -= min_val + max_val;
//        float filtered_volt = sum / (g_params.filter_window - 2);
//
//        float volt_diff = fabs(filtered_volt - g_antenna.last_volt);
//        if (g_antenna.last_volt != 0.0f && volt_diff < g_params.volt_fluct_thresh) {
//            printf("电压波动%.3fV（小于阈值），沿用上次值：%.2fV\n",
//                volt_diff, g_antenna.last_volt);
//            filtered_volt = g_antenna.last_volt;
//        }
//        else {
//            printf("模拟采集电压（滤波后）：%.2fV\n", filtered_volt);
//            g_antenna.last_volt = filtered_volt;
//        }
//        g_antenna.current_volt = filtered_volt;
//
//        free(samples);
//
//        if (g_antenna.is_complete) {
//            printf("\n----- 开始模拟峰值确认（3×3网格扫描）-----\n");
//            calc_peak_confirm(get_sim_voltage);
//            // 新增：明确打印最终确认的最大电压，与实地模块格式一致
//            printf("模拟峰值确认完成：最终位置 Az=%.1f°, El=%.1f°, 确认后最大电压=%.2fV\n",
//                g_antenna.current_az, g_antenna.current_el, g_antenna.max_volt);
//            break;
//        }
//        else {
//            calc_next_target(get_sim_voltage);
//            printf("下一次目标角度：Az=%.1f°, El=%.1f°（当前步长：%.1f°）\n",
//                g_antenna.next_az, g_antenna.next_el, g_antenna.step);
//            g_antenna.iter_count++;
//        }
//    }
//
//    // 【修复3：模拟结果中补充最大电压打印，信息更完整】
//    printf("\n===== 模拟搜索完成 =====\n");
//    printf("最终锁定位置：Az=%.1f°, El=%.1f°\n",
//        g_antenna.current_az, g_antenna.current_el);
//    printf("最终确认的最大信号电压：%.2fV\n", g_antenna.max_volt); // 新增：最大电压
//    printf("与模拟信标偏差：Az=%.1f°, El=%.1f°\n",
//        fabs(g_antenna.current_az - 150.0f), fabs(g_antenna.current_el - 60.0f));
//}
//
//// -------------------------- 入口函数 --------------------------
//int main() {
//    simulation_run();  // 模拟验证模式
//    // antenna_control_main();  // 实地控制模式
//
//    system("pause");
//    return 0;
//}