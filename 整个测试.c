#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h> 
#include <dirent.h>
#include <sys/mman.h>
#include <unistd.h>
#include <dirent.h>    // 目录遍历
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <signal.h> // 添加信号处理库，防止管道断裂导致程序退出
#include <sys/time.h> // 用于获取毫秒级时间，判断长按和连击
#include <sys/ioctl.h>
#include <pthread.h> //线程头文件
#include <time.h>
#include <math.h>
#include "font.h" 
#include "cJSON.h" 
#include <linux/videodev2.h>//新增摄像头相关头文件
#include <linux/input.h>

#define BG_BMP_PATH    "./beijing.bmp"     
// 车主/访客图片参数（垂直布局）
#define CHEZHU_BMP_PATH  "./guanliyuan.bmp"    // 车主图片路径
#define FANGKE_BMP_PATH   "./yonghu.bmp"       // 访客图片路径
#define BMP_SIZE_100    (100*100*3)             // 100×100 BMP像素数据大小
#define CHEZHU_X        250                    // 车主图片左下角X
#define CHEZHU_Y        120                    // 车主图片左下角Y
#define FANGKE_X        250                    // 访客图片左下角X（与车主同列）
#define FANGKE_Y        240                    // 访客图片左下角Y（垂直相隔20像素）
// 文字样式（白色、加粗）
#define TEXT_COLOR     0xFFFFFFFF           // 白色字体（RGBA：R=255,G=255,B=255,A=0）
#define TEXT_SIZE      2                    // 字号为2
#define TEXT_OFFSET_X  10                   // 文字在图片右侧偏移10像素
#define BOLD_OFFSET    1                    // 加粗偏移量（1像素）

// 密码输入界面相关宏
#define PWD_INPUT_X     200                 // 密码输入框左上角X
#define PWD_INPUT_Y     150                 // 密码输入框左上角Y
#define PWD_INPUT_LEN   6                   // 密码最大长度（6位）
#define NUM_BTN_SIZE    52                  // 数字按键图片尺寸（52*52）
#define NUM_BTN_GAP     20                  // 数字按键间距
#define NUM_BTN_START_X 280                 // 数字按键起始X坐标
#define NUM_BTN_START_Y 180                 // 数字按键起始Y坐标
#define NUM_BMP_PATH_PREFIX "./shu_dir/"            // 数字按键图片路径前缀（1.bmp ~ 9.bmp, 0.bmp）
//删除键宏定义
#define DEL_BMP_PATH    "./shu_dir/huiche.bmp"         // 删除键图片路径
#define DEL_BTN_X       (NUM_BTN_START_X + 2*(NUM_BTN_SIZE + NUM_BTN_GAP))
#define DEL_BTN_Y       (NUM_BTN_START_Y + 3*(NUM_BTN_SIZE + NUM_BTN_GAP))

// 主功能界面图片坐标/尺寸/路径宏定义
#define ZUOCE_BMP_PATH   "./tubiao/zuoce.bmp"
#define ZUOCE_X          10          // 左侧图标X起始
#define ZUOCE_Y          10          // 左侧图标Y起始
#define ZUOCE_WIDTH      100         // 左侧图标宽度
#define ZUOCE_HEIGHT     460         // 左侧图标高度

// 语音部分
#define YOUSHANG_BMP_PATH "./tubiao/youshang.bmp"
#define YOUSHANG_X       (ZUOCE_X + ZUOCE_WIDTH + 10)  // 与左侧图标间隔10
#define YOUSHANG_Y       10
#define YOUSHANG_WIDTH   337         // 语音部分宽度  
#define YOUSHANG_HEIGHT  68          // 语音部分高度

// 主页音乐部分
#define YINBEI_BMP_PATH  "./tubiao/yinbei.bmp"
#define YINBEI_X          YOUSHANG_X 
#define YINBEI_Y         (YOUSHANG_Y + YOUSHANG_HEIGHT + 10) 
#define YINBEI_WIDTH     345         // 音乐部分宽度
#define YINBEI_HEIGHT    170         // 音乐部分高度

// yinbei区域播放/暂停按钮宏
#define YINBEI_PLAY_BTN_W 100  // 按钮宽
#define YINBEI_PLAY_BTN_H 60   // 按钮高
#define YINBEI_BO_BMP_PATH "./tubiao/bo.bmp"     // 播放按钮路径（你提供的）
#define YINBEI_ZHANG_BMP_PATH "./tubiao/zhan.bmp" // 暂停按钮路径（你提供的）

//天气部分
#define TIANBEI_BMP_PATH "./tubiao/tianbei.bmp"
#define TIANBEI_X        YINBEI_X
#define TIANBEI_Y        (YINBEI_Y + YINBEI_HEIGHT + 10)  // 与YINBEI间隔10
#define TIANBEI_WIDTH    345         // 天气部分宽度
#define TIANBEI_HEIGHT   170         // 天气部分高度

#define YOUXIA_BMP_PATH  "./tubiao/youxia.bmp"
#define YOUXIA_X         (YINBEI_X + YINBEI_WIDTH + 10)  // 与yinbei间隔10
#define YOUXIA_Y          YINBEI_Y
#define YOUXIA_WIDTH     295        // 右下宽度
#define YOUXIA_HEIGHT    360        // 右下高度

#define SHEZHI_BMP_PATH  "./tubiao/shezhi.bmp"
#define SHEZHI_X         (YOUXIA_X + YOUXIA_WIDTH -100)  // 
#define SHEZHI_Y          (YOUXIA_Y -78)                //与youxia间隔10
#define SHEZHI_WIDTH     100        // 设置宽度
#define SHEZHI_HEIGHT    68         // 设置高度

// 右侧大图显示功能
#define GONGBEI_BMP_PATH "./tubiao/gongbei.bmp"
#define GONGBEI_WIDTH    600
#define GONGBEI_HEIGHT   380
#define GONGBEI_X        (ZUOCE_X + ZUOCE_WIDTH + 10)  // 与左侧图标间隔10
#define GONGBEI_Y        90

// 左侧图标点击区域定义
// 每个图标高68，宽100，在左侧区域内垂直排列
#define LEFT_ICON_WIDTH  100         // 图标宽度为100
#define LEFT_ICON_HEIGHT 68          // 图标高度为68
// 左侧区域总高度460，6个图标总高度408
#define LEFT_ICON_COUNT  6
// 左侧图标的Y坐标起始位置（从顶部开始，等间距排列）
#define LEFT_ICON_START_Y (ZUOCE_Y + 26)  // 计算得到的起始Y坐标，使图标在左侧区域内居中显示

// 音乐界面
#define MUSIC_BMP_PATH "./tubiao/zhuyin.bmp"  // 音乐主界面图（宽660高300）
#define MUSIC_WIDTH 600     // 宽度
#define MUSIC_HEIGHT 380    // 高度
//起始坐标
#define MUSIC_X (ZUOCE_X + ZUOCE_WIDTH + 10)  // 与左侧图标间隔10
#define MUSIC_Y 90  // 音乐界面Y坐标

// 播放/暂停按钮
#define BOFANG_BMP_PATH "./tubiao/bofang.bmp"   // 播放按钮（84x68）
#define TINGZHI_BMP_PATH "./tubiao/tingzhi.bmp" // 暂停按钮（84x68）
#define PLAY_BTN_W 76   //暂停/播放按钮宽度
#define PLAY_BTN_H 78   //暂停/播放按钮高度

// 音乐功能按钮栏（主图底部的功能区）
#define MUSIC_FUNC_BAR_Y (MUSIC_Y + MUSIC_HEIGHT - PLAY_BTN_H-9)  // 功能栏Y起始：主图Y + 主图高度 - 按钮高度
#define MUSIC_FUNC_BAR_H 78                            // 功能栏高度：与播放/暂停按钮高度一致（68像素）                                    // 功能栏按钮总数：菜单/上一首/播放/下一首/音量减/音量图标/音量加
#define MUSIC_FUNC_BTN_W (MUSIC_WIDTH / 7)       // 单个功能按钮宽度：主图宽度均分7份（实现按钮均分布局）

// 各功能按钮的X起始坐标
#define MENU_BTN_X MUSIC_X                          // 菜单按钮X起始：与音乐主图X起始一致
#define PREV_BTN_X (MENU_BTN_X + MUSIC_FUNC_BTN_W)  // 上一首按钮X起始：菜单按钮X + 单个按钮宽度
#define PLAY_BTN_X (PREV_BTN_X + MUSIC_FUNC_BTN_W+10)  // 播放/暂停按钮X起始：上一首按钮X + 单个按钮宽度
#define NEXT_BTN_X (PLAY_BTN_X + MUSIC_FUNC_BTN_W)  // 下一首按钮X起始：播放按钮X + 单个按钮宽度
#define VOL_DOWN_BTN_X (NEXT_BTN_X + MUSIC_FUNC_BTN_W) // 音量减按钮X起始：下一首按钮X + 单个按钮宽度
#define VOL_ICON_BTN_X (VOL_DOWN_BTN_X + MUSIC_FUNC_BTN_W) // 音量图标按钮X起始：音量减按钮X + 单个按钮宽度（无交互，仅展示）
#define VOL_UP_BTN_X (VOL_ICON_BTN_X + MUSIC_FUNC_BTN_W) // 音量加按钮X起始：音量图标按钮X + 单个按钮宽度

// 歌曲名显示参数（界面文本展示）
#define SONG_NAME_SIZE 1                            // 歌曲名字体大小：为“车主”字样的1/2（原车主字号为2）
#define SONG_NAME_COLOR 0xFFFFFFFF                  // 歌曲名字体颜色：纯白色（RGBA格式：R=255,G=255,B=255,A=0）
#define SONG_NAME_X (MUSIC_X + 20)                  // 歌曲名X起始：音乐主图X + 20像素（左侧留出边距）
#define SONG_NAME_Y (MUSIC_Y + 20)                  // 歌曲名Y起始：音乐主图Y + 20像素（顶部留出边距）

// 按钮坐标：yinbei区域内暂停/播放坐标
#define YINBEI_PLAY_BTN_X (YINBEI_X + YINBEI_WIDTH/2 - YINBEI_PLAY_BTN_W/2)
#define YINBEI_PLAY_BTN_Y (YINBEI_Y + YINBEI_HEIGHT/2 - YINBEI_PLAY_BTN_H/2+45)

// yinbei区域点击坐标宏定义
#define YINBEI_CONTROL_AREA_Y (YINBEI_Y + YINBEI_HEIGHT - 80)  // 控制区域Y坐标（底部）
#define YINBEI_CONTROL_HEIGHT 60                               // 控制区域高度

// 主页音乐控制按钮区域宽度划分（三等分）
#define YINBEI_PREV_AREA_X YINBEI_X                            // 上一首区域起始X
#define YINBEI_PREV_AREA_WIDTH (YINBEI_WIDTH/3)                // 上一首区域宽度
#define YINBEI_PLAY_AREA_X (YINBEI_X + YINBEI_WIDTH/3)         // 播放/暂停区域起始X
#define YINBEI_PLAY_AREA_WIDTH (YINBEI_WIDTH/3)                // 播放/暂停区域宽度
#define YINBEI_NEXT_AREA_X (YINBEI_X + 2*YINBEI_WIDTH/3)       // 下一首区域起始X
#define YINBEI_NEXT_AREA_WIDTH (YINBEI_WIDTH/3)                // 下一首区域宽度

// 歌曲名显示在yinbei区域上方
#define YINBEI_SONG_NAME_Y (YINBEI_Y + 40)                     // 歌曲名Y坐标
#define YINBEI_SONG_NAME_SIZE 1                                // 歌曲名字号

// 修改歌曲列表每页显示数量
#define SONGS_PER_PAGE 6                                       // 每页显示6首歌曲

// 歌曲列表相关宏定义
#define SONG_LIST_X (MUSIC_X + 30)                               // 歌曲列表X坐标
#define SONG_LIST_Y (MUSIC_Y + 25)                             // 歌曲列表Y坐标
#define SONG_ITEM_HEIGHT 40                                    // 每首歌曲显示高度
#define SONG_ITEM_WIDTH 550                                    // 每首歌曲显示宽度

// 相册功能相关宏定义
#define ALBUM_MODE 3          // current_right_mode = 3 表示相册功能
// 相册子模式：0-主界面 1-图片浏览 2-视频播放
#define TUPIAN_BTN_X         (GONGBEI_X + 130)    // 图片按钮X坐标
#define TUPIAN_BTN_Y         (GONGBEI_Y + 110)    // 图片按钮Y坐标
#define TUPIAN_BTN_WIDTH     160                  // 图片按钮宽度
#define TUPIAN_BTN_HEIGHT    160                  // 图片按钮高度
#define TUPIAN_BMP_PATH      "./tubiao/tupian.bmp"// 图片按钮图片路径

#define SHIPIN_BTN_X         (TUPIAN_BTN_X + TUPIAN_BTN_WIDTH + 20) // 视频按钮X坐标
#define SHIPIN_BTN_Y         TUPIAN_BTN_Y                          // 视频按钮Y坐标
#define SHIPIN_BTN_WIDTH     160                                   // 视频按钮宽度
#define SHIPIN_BTN_HEIGHT    160                                   // 视频按钮高度
#define SHIPIN_BMP_PATH      "./tubiao/shipin.bmp"                 // 视频按钮图片路径

// 图片/视频显示坐标（基于gongbei.bmp）
#define MEDIA_DISPLAY_X      (GONGBEI_X + 100)    // 媒体显示X坐标
#define MEDIA_DISPLAY_Y      (GONGBEI_Y + 40)     // 媒体显示Y坐标
#define MEDIA_DISPLAY_WIDTH  400                  // 媒体显示宽度
#define MEDIA_DISPLAY_HEIGHT 300                  // 媒体显示高度

// 上一张/下一张点击区域（基于gongbei.bmp）
#define PREV_MEDIA_AREA_X    GONGBEI_X            // 上一个媒体点击区域X起始
#define PREV_MEDIA_AREA_W    100                  // 上一个媒体点击区域宽度
#define NEXT_MEDIA_AREA_X    (GONGBEI_X + GONGBEI_WIDTH - 100) // 下一个媒体点击区域X起始
#define NEXT_MEDIA_AREA_W    100                  // 下一个媒体点击区域宽度

// 图片/视频目录
#define PIC_DIR_PATH         "./zaopian"          // 图片目录
#define VIDEO_DIR_PATH       "./shipin"           // 视频目录

//区域划分： [上一部] [后退] [播放/暂停] [快进] [下一部]
#define VIDEO_CTRL_Y      (GONGBEI_Y + GONGBEI_HEIGHT - 80) // 控制栏Y起点
#define VIDEO_CTRL_H      80                                // 控制栏高度
#define VIDEO_BTN_WIDTH   (GONGBEI_WIDTH / 5)               // 每个按钮宽 120像素

// 各按钮X坐标起始点
#define VID_BTN_PREV_FILE_X  GONGBEI_X                          // 上一部
#define VID_BTN_REWIND_X     (GONGBEI_X + VIDEO_BTN_WIDTH)      // 后退
#define VID_BTN_PLAY_X       (GONGBEI_X + VIDEO_BTN_WIDTH * 2)  // 播放/暂停
#define VID_BTN_FORWARD_X    (GONGBEI_X + VIDEO_BTN_WIDTH * 3)  // 快进
#define VID_BTN_NEXT_FILE_X  (GONGBEI_X + VIDEO_BTN_WIDTH * 4)  // 下一部

// 视频时间追踪变量
double current_video_pos = 0.0;    // 当前播放时间（秒）
double total_video_duration = 0.0; // 视频总时长（秒）

// 返回按钮区域
#define VIDEO_BACK_BTN_X (GONGBEI_X + GONGBEI_WIDTH/2 - 50)     // 返回按钮X
#define VIDEO_BACK_BTN_Y (GONGBEI_Y + GONGBEI_HEIGHT - 40)      // 返回按钮Y
#define VIDEO_BACK_BTN_WIDTH 100                                // 返回按钮宽度
#define VIDEO_BACK_BTN_HEIGHT 30                                // 返回按钮高度

// 视频播放/暂停按钮宏（宽76高78，居中显示）
#define VIDEO_PLAY_BTN_W 76
#define VIDEO_PLAY_BTN_H 78
#define VIDEO_PLAY_BTN_X (GONGBEI_X + GONGBEI_WIDTH/2 - VIDEO_PLAY_BTN_W/2)
#define VIDEO_PLAY_BTN_Y (GONGBEI_Y + GONGBEI_HEIGHT/2 - VIDEO_PLAY_BTN_H/2)

// 调整快进/后退文字Y坐标
#define VIDEO_TIPS_Y (GONGBEI_Y + 200)

// 视频控制命令管道路径
#define MPLAYER_FIFO_PATH "/tmp/mplayer_fifo"

// 快进/后退按钮大小 (假设为80x80，根据图标调整)
#define VID_SIDE_BTN_W 80
#define VID_SIDE_BTN_H 80

// 后退键 (左侧)：X与“上一部”左边对齐，Y与中间播放键对齐
#define VID_REWIND_X    VID_BTN_PREV_FILE_X 
#define VID_REWIND_Y    VIDEO_PLAY_BTN_Y

// 快进键 (右侧)：X与“下一部”左边对齐(或根据对称性调整)，Y与中间播放键对齐
#define VID_FORWARD_X   VID_BTN_NEXT_FILE_X
#define VID_FORWARD_Y   VIDEO_PLAY_BTN_Y

// 高德地图API
#define AMAP_KEY "e832090df7c8ff7f2216613800b25540"
// 定义文件路径
#define MAP_JPG_PATH "/tmp/amap_online.jpg"
#define MAP_BMP_PATH "/tmp/amap_online.bmp"
// 定义ffmpeg路径 (假设就在当前程序同级目录)
#define FFMPEG_PATH  "./ffmpeg"



// ================== 新增摄像头相关结构体与变量 ==================
// 摄像头数据结构体
struct camera_info {
    int fd;
    int width;
    int height;
    unsigned char **buf;
    int *buf_size;
    int buf_num;
    int buf_index;
};

// YUV转RGB的查找表（为了加速显示）
int R[256][256];
int G[256][256][256];
int B[256][256];

// 摄像头线程控制标志
volatile int camera_thread_running = 0; 
pthread_t cam_tid; // 线程ID

// 颜色定义 (假设显存是 32bpp ARGB888 格式)
#define LINE_COLOR_RED    0xFFFF0000  // 红色 (停止区)
#define LINE_COLOR_YELLOW 0xFFFFFF00  // 黄色 (警告区)
#define LINE_COLOR_GREEN  0xFF00FF00  // 绿色 (安全区)


// 设置界面相关参数
#define SETTING_OPT_W   200
#define SETTING_OPT_H   60
#define SETTING_BTN_PWD_X   (GONGBEI_X + 200)
#define SETTING_BTN_PWD_Y   (GONGBEI_Y + 100)
#define SETTING_BTN_SOS_X   (GONGBEI_X + 200)
#define SETTING_BTN_SOS_Y   (GONGBEI_Y + 200)

// 退出功能宏定义
#define EXIT_BMP_PATH    "./tubiao/tuichu.bmp"
#define EXIT_BTN_W       68
#define EXIT_BTN_H       68
// X坐标计算：设置按钮起始X(SHEZHI_X) - 间隔(10) - 退出按钮自身宽度(EXIT_BTN_W)
#define EXIT_BTN_X       (SHEZHI_X - 10 - EXIT_BTN_W) 
// Y坐标计算：与设置按钮保持同一高度
#define EXIT_BTN_Y       SHEZHI_Y

// 联系人结构体
typedef struct 
{
    char title[32]; // 称呼 (如: 1.父亲)
    char phone[20]; // 电话号码
} Contact;

Contact contacts[10]; // 最多存储10个联系人
int contact_count = 0;

// 设置模式子状态: 0-主设置菜单, 1-修改密码, 2-修改联系人
int settings_sub_mode = 0; 

// SOS相关变量
struct timeval last_click_time;
int click_count = 0;
// 记录最后一次按压持续时间(毫秒)
long last_press_duration_ms = 0;
// SOS运行状态锁：0-空闲，1-正在运行 
volatile int is_sos_running = 0;     
//文件作用域
static struct timeval last_sos_click_time = {0, 0};
// 连击计数器，用于判断是否连击
static int sos_click_count = 0;     

// 全局变量记录当前状态
int current_right_mode = 0; // 0:主界面 1:其他功能
// 身份定义
int current_user_role = 0;  // 1: 车主, 2: 访客
// 在全局变量声明部分添加视频播放状态变量
int video_play_status = 0;  // 视频播放状态：0-未播放 1-播放中 2-暂停
//全部变量，触摸屏文件描述符
int touch_fd=-1;
//显示屏描述符
int lcd_fd=-1;
//内存映射描述符
char *p=NULL;
//图片描述符
int bmp_fd=-1;

// 我的经纬度坐标
double curr_lng = 103.85977;
double curr_lat = 30.782665;

// 地图控制变量 
int map_zoom = 15;          // 默认缩放级别 (高德静态图通常支持 3-17)
double mark_lng = 0.0;      // 标记点经度
double mark_lat = 0.0;      // 标记点纬度
int has_marker = 0;         // 是否显示标记：0-无，1-有

// 地图控制按钮区域定义
#define ZOOM_IN_BTN_X   700
#define ZOOM_IN_BTN_Y   300
#define ZOOM_OUT_BTN_X  700
#define ZOOM_OUT_BTN_Y  380
#define ZOOM_BTN_W      60
#define ZOOM_BTN_H      60
// 天气API
#define SENIVERSE_KEY "SZQ7-JJMf4YDmfHf5"
// API地址 (免费版使用 devapi)
#define API_NOW_URL   "http://api.seniverse.com/v3/weather/now.json"
#define API_DAILY_URL "http://api.seniverse.com/v3/weather/daily.json"
#define WEATHER_JSON_NOW "/tmp/weather_now.json"
#define WEATHER_JSON_DAILY "/tmp/weather_daily.json"

// 天气数据结构体
typedef struct {
    char date[16];        // 日期（YYYY-MM-DD）
    char text_day[32];    // 白天天气描述
    int temp_high;        // 最高温度（整数）
    int temp_low;         // 最低温度（整数）
} DailyInfo

struct {
    char now_text[32];  // 实时天气 (晴)
    char now_temp[8];   // 实时温度 (25)
    char city_name[64]; // 暂时忽略，和风经纬度查询不直接返回城市名，需调另一个API，这里简化
    DailyInfo daily[15];// 存储预报
    int daily_count;    // 实际获取天数
} weather_cache;

int weather_view_mode = 0; // 0:主页, 1:趋势图
int weather_page_start = 0; // 趋势图翻页起始索引
// ================== 天气专用字模库 (16x16点阵) ==================
// 包含常见天气字符：晴、多、云、阴、雨、雪、雷、阵
// 格式：每字32字节，从左到右，从上到下

// 字模索引枚举
enum WeatherIconIdx {
    W_QING = 0,  // 晴
    W_DUO,       // 多
    W_YUN,       // 云
    W_YIN,       // 阴
    W_YU,        // 雨
    W_XUE,       // 雪
    W_LEI,       // 雷
    W_ZHEN       // 阵
};

// 16x16 汉字点阵数据 (宋体/黑体风格)
const unsigned char weather_font_16x16[][32] = 
{
    // 0: 晴 (标准的"晴"字)
    {0x00,0x00,0x1F,0xF0,0x10,0x10,0x10,0x10,0x1F,0xF0,0x10,0x10,0x10,0x10,0x1F,0xF0,
     0x00,0x00,0x3F,0xF8,0x20,0x08,0x20,0x08,0x20,0x08,0x3F,0xF8,0x20,0x08,0x20,0x08},
    // 1: 多 ("多")
    {0x08,0x20,0x08,0x20,0x0B,0xFC,0x10,0x20,0x10,0x20,0x31,0xE0,0x50,0x00,0x9F,0xF0,
     0x04,0x10,0x04,0x10,0x07,0xF0,0x04,0x10,0x04,0x10,0x09,0x90,0x10,0x00,0x3F,0xF8},
    // 2: 云 ("云")
    {0x00,0x20,0x00,0x20,0x3F,0xFE,0x00,0x20,0x00,0x20,0x00,0x20,0x01,0xF8,0x0E,0x00,
     0x04,0x00,0x18,0x00,0x20,0x80,0x43,0x60,0x80,0x10,0x00,0x08,0x00,0x0C,0x00,0x00},
    // 3: 阴 ("阴")
    {0x00,0x00,0x3F,0xF8,0x24,0x48,0x24,0x48,0x24,0x48,0x3F,0xF8,0x24,0x48,0x24,0x48,
     0x24,0x48,0x24,0x48,0x24,0x48,0x24,0x48,0x22,0x08,0x42,0x08,0x81,0xE8,0x00,0x00},
    // 4: 雨 ("雨")
    {0x00,0x00,0x1F,0xFC,0x10,0x04,0x10,0x04,0x17,0xD4,0x14,0x54,0x14,0x54,0x17,0xD4,
     0x10,0x04,0x10,0x04,0x17,0xD4,0x14,0x54,0x14,0x54,0x17,0xD4,0x10,0x04,0x1F,0xFE},
    // 5: 雪 ("雪")
    {0x00,0x00,0x1F,0xFC,0x01,0x00,0x09,0x20,0x09,0x20,0x1F,0xFC,0x09,0x20,0x09,0x20,
     0x09,0x20,0x1F,0xFC,0x00,0x00,0x08,0x20,0x08,0x20,0x3F,0xFE,0x08,0x20,0x08,0x20},
    // 6: 雷 ("雷")
    {0x00,0x00,0x1F,0xFC,0x14,0x50,0x14,0x50,0x1F,0xFC,0x14,0x50,0x14,0x50,0x1F,0xFC,
     0x00,0x00,0x01,0x80,0x03,0x60,0x02,0x40,0x1C,0x70,0x08,0x18,0x00,0x0C,0x00,0x00},
    // 7: 阵 ("阵")
    {0x00,0x00,0x3F,0xF8,0x24,0x10,0x24,0x10,0x22,0x20,0x22,0x20,0x21,0x40,0x3F,0xFE,
     0x20,0x40,0x20,0x40,0x20,0x40,0x20,0x40,0x20,0x40,0x20,0x40,0x20,0x40,0x00,0x00},
    // 8: 大 ("大")
    {0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0xFF,0xFE,0x01,0x00,0x01,0x00,0x01,0x00,
     0x02,0x80,0x02,0x80,0x04,0x40,0x04,0x40,0x08,0x20,0x10,0x10,0x20,0x08,0x40,0x04},
    // 9: 中 ("中")
    {0x01,0x00,0x01,0x00,0x01,0x00,0x3F,0xF8,0x21,0x08,0x21,0x08,0x21,0x08,0x21,0x08,
     0x21,0x08,0x3F,0xF8,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00},
    // 10: 小 ("小")
    {0x00,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x11,0x10,
     0x11,0x10,0x21,0x08,0x21,0x08,0x41,0x04,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00},
};

// ================== 天气映射相关定义 ==================

// 1. 定义结构体：建立 UTF-8 hex 和 GB2312 字符串的对应关系
typedef struct {
    const char *utf8_code;   // 用于匹配 API 数据
    const char *gbk_display; // 用于屏幕显示中文
    int color_code;          // 字体颜色
    const char *icon_path;   // 【新增】图片路径 (80x80)
} WeatherMap;

// 天气映射表
WeatherMap weather_map[] = {
    // 1. 雨夹雪 (Sleet) -> yujiaxue.bmp
    // 匹配 "雨" 和 "雪" 两个字同时出现的情况，或者特定的API编码
    {"\xE9\x9B\xA8\xE5\xA4\xB9\xE9\x9B\xAA", "雨夹雪", 0xFFFFFFFF, "./tubiao/yujiaxue.bmp"},

    // 2. 晴 (Sunny) -> qing.bmp
    {"\xE6\x99\xB4", "晴", 0xFFFF0000, "./tubiao/qing.bmp"},

    // 3. 多云 (Cloudy) -> duoyun.bmp
    {"\xE5\xA4\x9A\xE4\xBA\x91", "多云", 0xFFFFFF00, "./tubiao/duoyun.bmp"},

    // 4. 阴 (Overcast) -> yin.bmp
    {"\xE9\x98\xB4", "阴", 0xFFCCCCCC, "./tubiao/yin.bmp"},

    // 5. 雪 (Snow) -> xue.bmp
    {"\xE9\x9B\xAA", "雪", 0xFFFFFFFF, "./tubiao/xue.bmp"},

    // 6. 雷 (Thunder) -> 暂时用雨代替，或者你可以做个 lei.bmp
    {"\xE9\x9B\xB7", "雷阵雨", 0xFFAA00FF, "./tubiao/yu.bmp"}, 

    // 7. 各种雨 (Rain) -> yu.bmp
    {"\xE9\x9B\xA8", "雨", 0xFF00AAFF, "./tubiao/yu.bmp"}, // 包含小雨、中雨、大雨、阵雨

    // 8. 雾 (Fog) -> wu.bmp
    {"\xE9\x9B\xBE", "雾", 0xFFDDDDDD, "./tubiao/wu.bmp"},
    {NULL, NULL, 0, NULL} // 结束标记
};


// 音乐相关全局变量
char music_paths[15][256];  // 存储yin目录下的mp3路径
int music_count = 0;        // 实际音乐文件数量
int current_music_idx = 0;  // 当前播放的音乐索引
int play_status = 0;        // 播放状态：0-未播放 1-播放中 2-暂停中

// 歌曲列表相关全局变量
int song_list_mode = 0;     // 0:音乐播放界面 1:歌曲列表界面
int song_list_start = 0;    // 歌曲列表起始索引

// 歌曲图片显示参数
#define SONG_IMAGE_SIZE 200               // 歌曲图片尺寸200x200
#define DEFAULT_SONG_IMAGE_PATH "./feng_music/default.bmp"  // 默认歌曲图片路径

// 相册图片相关全局变量
char pic_paths[15][256];     // 存储zaopian目录下的bmp路径
int pic_count = 0;           // 实际图片数量
int current_pic_idx = 0;     // 当前显示的图片索引

// 相册视频相关全局变量
char video_paths[15][256];   // 存储shipin目录下的视频路径
int video_count = 0;         // 实际视频数量
int current_video_idx = 0;   // 当前播放的视频索引
int album_sub_mode = 0;      // 相册子模式：0-主界面 1-图片 2-视频

//枚举滑动对应的操作,上下左右
enum hua
{
    UP,
    DOWN,
    LEFT,
    RIGHT
};

// 歌曲名映射结构体
typedef struct 
{
    const char* english_name; // 原英文名
    const char* chinese_name; // 对应的中文名
} SongNameMapping;

// 歌曲名映射表
// 结构体数组 + 线性搜索
SongNameMapping song_name_map[] = 
{
    {"dahuo", "打上花火\n米津玄师\n"},
    {"heiye", "黑夜问白天\n林俊杰\n"},
    {"fan_zhong", "反方向的钟\n周杰伦\n"},
    {"zhiyin", "只因你太美\nSWIN-S\n"},
    {"egao_kun", "尖叫坤\n枷锁\n"},
    {"zhiwo", "知我\n国风堂哦漏\n"},
    {"zhiming", "志明与春娇\n街道办GDC、欧阳耀莹\n"},
    {"wuming", "无名的人\n毛不易\n"},
    {"guanjianci", "关键词\n林俊杰\n"},
    {"cisheng", "此生不换\n青鸟飞鱼\n"},
    {NULL, NULL}  // 结束标记
};


//显示主功能界面
void show_main_func_ui(void);

//主功能交互
void handle_main_func_touch(void);
// 显示音乐功能界面
void show_music_ui(void);
// 视频控制命令发送函数
void send_mplayer_command(const char* cmd);
// 读取音乐目录
void open_music(void);
// 播放音乐
void play_music(int idx);
// 暂停音乐
void pause_music(void);
// 继续播放音乐
void resume_music(void);
// 提取歌曲名
char* get_song_name(const char* mp3_path);
// 获取歌手名
char* get_song_display_name(const char* mp3_path);
// 读取zaopian目录下的图片
void open_pic_dir(void);  
 // 读取shipin目录下的视频
void open_video_dir(void); 
// 显示相册主界面（图片/视频按钮）
void show_album_main_ui(void); 

// 显示图片浏览界面
void show_pic_browse_ui(void); 
// 显示视频播放界面
void show_video_play_ui(void); 
// 处理相册相关触摸
int handle_album_touch(int x, int y); 
int handle_media_slide(int slide_result); // 处理媒体滑动
void show_contact_edit_ui(void);        // 显示联系人编辑
void show_settings_ui(void);            // 显示设置界面

// SOS与辅助功能
void stop_sos(void);                    // 停止SOS
void load_contacts(void);               // 加载联系人
int check_touch_input(void);            // 检查触摸输入
void buzzer_beep(int seconds);          // 蜂鸣器响
void trigger_sos(void);                 // 触发SOS
void fill_background(void);             // 填充背景
void update_weather_data(void);         // 更新天气数据
void parse_weather_data(void);          // 解析天气数据

//打开显示屏
void open_lcd(void)
{
    //打开显示屏
    lcd_fd=open("/dev/fb0",O_RDWR);
    //判断是否打开成功
    if(lcd_fd<0)
    {
        perror("lcd_fd");
        return;
    }
    //映射
    p=mmap(NULL,800*480*4,PROT_READ | PROT_WRITE,MAP_SHARED,lcd_fd,0);
    //判断是否映射成功
    if(p==MAP_FAILED)
    {
        perror("p");
        return;
    }
}

//打开触摸屏
void tou(void)
{
    //打开触摸屏
    touch_fd=open("/dev/input/event0",O_RDWR);
    //判断是否打开成功
    if(touch_fd<0)
    {
        perror("touch_fd");
        return;
    }
}

//显示任意尺寸BMP图片的函数实现
//bmp_path为路径，左上角坐标，x为横坐标，y为纵坐标，width为宽度，height为高度
void show_bmp(const char *bmp_path, int x, int y, int width, int height) 
{
    // 打开BMP文件
    int bmp_fd = open(bmp_path, O_RDONLY);
    if (bmp_fd < 0) 
    {
        perror("open bmp failed");
        return;
    }
    
    // 跳过54字节的BMP文件头
    lseek(bmp_fd, 54, SEEK_SET);
    
    // 计算BMP每行实际字节数（4字节对齐）
    int bmp_row_bytes = ((width * 3 + 3) / 4) * 4;
    // 计算总数据大小
    int bmp_size = bmp_row_bytes * height;
    char *bmp_buf = malloc(bmp_size);
    if (!bmp_buf) 
    {
        close(bmp_fd);
        return;
    }
    memset(bmp_buf, 0, bmp_size);
    
    // 读取BMP像素数据
    read(bmp_fd, bmp_buf, bmp_size);
    
    // 渲染BMP到LCD
    for (int bmp_y = 0; bmp_y < height; bmp_y++) 
    {
        // 计算源数据行起始位置（考虑垂直翻转）
        // src_y: 图片数据中的行号
        int src_y = height - 1 - bmp_y;
        char *row_start = bmp_buf + src_y * bmp_row_bytes;
        
        for (int bmp_x = 0; bmp_x < width; bmp_x++) 
        {
            // 计算目标屏幕坐标
            int screen_x = x + bmp_x;
            int screen_y = y + bmp_y;
            
            // 检查是否在屏幕范围内
            if (screen_x < 0 || screen_x >= 800 || screen_y < 0 || screen_y >= 480) 
            {
                continue;
            }
            
            // 计算BMP数据索引（每个像素3字节）
            int bmp_idx = bmp_x * 3;
            
            // 计算LCD显存索引（每个像素4字节）
            int lcd_idx = (screen_y * 800 + screen_x) * 4;
            
            // 复制像素数据
            p[lcd_idx + 0] = row_start[bmp_idx + 0];  // B
            p[lcd_idx + 1] = row_start[bmp_idx + 1];  // G
            p[lcd_idx + 2] = row_start[bmp_idx + 2];  // R
            p[lcd_idx + 3] = 0;                       // A
        }
    }
    //释放堆内存
    free(bmp_buf);
    close(bmp_fd);
}

//填充全局背景
void fill_background(void) 
{
    // 打开背景图（800×480）
    int bg_fd = open(BG_BMP_PATH, O_RDWR);
    //判断是否打开成功
    if (bg_fd < 0) 
    {
        perror("打开背景图beijing.bmp失败");
        return;
    }
    //跳过54字节
    lseek(bg_fd, 54, SEEK_SET);
    //储存读取的图片信息
    char bg_buf[800*480*3] = {0};
    //读取图片信息
    read(bg_fd, bg_buf, 800*480*3);
    // 渲染背景到LCD（BGR→RGBA，垂直翻转）
    for (int y = 0; y < 480; y++) 
    {
        for (int x = 0; x < 800; x++) 
        {
            int bmp_y = 479 - y;
            int bg_idx = (bmp_y * 800 + x) * 3;
            int lcd_idx = (y * 800 + x) * 4;
            //对屏幕色彩赋值
            p[lcd_idx + 0] = bg_buf[bg_idx + 0];  //蓝色
            p[lcd_idx + 1] = bg_buf[bg_idx + 1];  //绿色
            p[lcd_idx + 2] = bg_buf[bg_idx + 2];  //红色
            p[lcd_idx + 3] = 0;                   // A
        }
    }
    //关闭背景
    close(bg_fd);
}

//获取点击坐标
void get_pos(int *x,int *y)
{
    //定义输入事件结构体：存储触摸屏的原始事件数据
    struct input_event buf;
    //死循环读取事件
    while(1)
    {
        //读取事件数据存入buf
        read(touch_fd,&buf,sizeof(buf));
        //第一步:判断是否为“绝对坐标事件”
        //（触摸屏的核心事件类型）
        //EV_ABS：Absolute Event，
        //绝对位置事件(触摸屏、摇杆等绝对位置设备）
        if(buf.type==EV_ABS)
        {
            //第二步:判断是X轴还是Y轴
            if(buf.code==ABS_X)
            {
                // 黑色版本：坐标归一化
                *x=buf.value*800/1024;
            }
            if(buf.code==ABS_Y)
            {
                //黑色版本坐标归一化
                *y=buf.value*480/600;
            }
        }
        //第三步：判断手指是否松开（退出循环的条件）
        //EV_KEY：按键事件（触摸屏的“触摸/松开”被识别为按键事件）
        //BTN_TOUCH：触摸屏触摸按键（按下=1，松开=0）
        //buf.value == 0：手指松开
        if(buf.type==EV_KEY && buf.code==BTN_TOUCH && buf.value==0)
        {
             break;  //退出循环，结束本次坐标读取
        }   
    }
}

//获取滑动坐标
int get_slide(int *x, int *y)
{
    //事件输入结构体
    struct input_event sli;
    //ax,ay按下时坐标，sx,sy松开时坐标
    int ax, ay, sx, sy;
    // 临时坐标(temp_x/temp_y)、坐标差值(cha_x/cha_y)
    int temp_x, temp_y, cha_x, cha_y;
    struct timeval start_time, end_time; // 计时变量
    // 循环读取触摸屏事件，直到检测到完整的"按下-松开"流程
    while(1)
    {
        // 从触摸屏设备文件描述符读取一个输入事件，存储到sli结构体
        read(touch_fd, &sli, sizeof(sli));
        // 若事件类型为绝对坐标事件(EV_ABS)，且是X轴坐标(ABS_X)，记录当前X轴临时坐标
        if(sli.type==EV_ABS && sli.code==ABS_X) 
        {
            temp_x=sli.value;
        }  // 若事件类型为绝对坐标事件(EV_ABS)，且是Y轴坐标(ABS_Y)，记录当前Y轴临时坐标
        else if(sli.type==EV_ABS && sli.code==ABS_Y) 
        {
            temp_y=sli.value;
        }
        // 若事件类型为按键事件(EV_KEY)，且是触摸屏触摸按键(BTN_TOUCH)（对应触摸按下/松开）
        if(sli.type==EV_KEY && sli.code==BTN_TOUCH)
        {
            if(sli.value==1) // 按下
            {
                ax=temp_x; 
                ay=temp_y;
                // 获取系统时间
                gettimeofday(&start_time, NULL); // 记录按下时间
            }
            else if(sli.value==0) // 松开
            {
                sx=temp_x; 
                sy=temp_y;
                // 获取当前系统时间，记录触摸松开的结束时间
                gettimeofday(&end_time, NULL);
                // 计算按压时间
                // 1. 计算秒的差值
                long seconds = end_time.tv_sec - start_time.tv_sec;
                // 2. 计算微秒的差值
                long useconds = end_time.tv_usec - start_time.tv_usec;
                // 3. 转换为毫秒并四舍五入
                last_press_duration_ms = ((seconds) * 1000 + useconds/1000.0) + 0.5;
                break;
            }
        }
    }
   
    //获取按下松开时横纵坐标差值
    cha_x=sx-ax;
    cha_y=sy-ay;
    //计算按下松开时坐标直接距离,使用hypot函数
    if(cha_x*cha_x+cha_y*cha_y>50*50)
    {
        //设置为无效坐标，标记为滑动事件
        *x=-1;
        *y=-1;
        //使用fabs比较绝对值
        //如果x轴差值更大，证明是水平滑动
        if(fabs(cha_x)>fabs(cha_y))
        {
            //屏幕的x轴向右越来越大
            //差值是用松开时坐标减去按下时坐标
            //如果大于0说明向右滑
            if(cha_x>0)
            {
                //向右滑
                return RIGHT;
            }
            else
            {
                //向左滑
                return LEFT;
            }
        }
        //y轴差值更大证明是竖直滑动
        else if(fabs(cha_x)<=fabs(cha_y))
        {
            //屏幕的y轴向下值越来越大
            //大于0证明向下滑
            if(cha_y>0)
            {
                //向下滑
                return DOWN;
            }
            //小于0证明向上滑
            else
            {
                //向上滑
                return UP;
            }
        } 
    }
    else
    {
        //黑色边框的坐标值
        //返回松开时x,y的坐标
        *x =sx*800/1024;
        *y =sy*480/600;
        //表示点击
        return -1;
    }
}

//显示100*100 BMP图片（叠加在背景上）
void show_deng(const char *bmp_path, int x, int y) 
{
    //通用绘制函数
   show_bmp(bmp_path, x, y, 100, 100);
}

//加粗字体
void Display_bold_characterX(int x, int y, char *str, int color, int size)
{
    // 第一次：原位置绘制（基础层）
    Display_characterX(x, y, str, color, size);
    // 第二次：右偏移1像素绘制（加粗层）
    Display_characterX(x + BOLD_OFFSET, y, str, color, size);
    // 可选：再下偏移1像素，加粗效果更明显
    Display_characterX(x, y + BOLD_OFFSET, str, color, size);
}

//登录选择界面
void login(void) 
{
    //填充全局背景
    fill_background();
    //显示车主图片（250,200）
    show_deng(CHEZHU_BMP_PATH, CHEZHU_X, CHEZHU_Y);
    //显示访客图片（250,240）
    show_deng(FANGKE_BMP_PATH, FANGKE_X, FANGKE_Y);

    // 绘制图片右侧文字（白色、竖向对齐）
    // 车主文字横坐标
    int CHEZHU_text_x = CHEZHU_X + 100 + TEXT_OFFSET_X;
    //车主文字纵坐标
    int CHEZHU_text_y = CHEZHU_Y + (100 - (4 * 16 * TEXT_SIZE)) / 2+40;  // "车主"4个字符，单字符16像素
    //绘制文字
    Display_bold_characterX(CHEZHU_text_x, CHEZHU_text_y, "车主", TEXT_COLOR, TEXT_SIZE);
    // 访客文字横坐标
    int FANGKE_text_x = FANGKE_X + 100 + TEXT_OFFSET_X;
    //访客文字纵坐标
    int FANGKE_text_y = FANGKE_Y + (100 - (2 * 16 * TEXT_SIZE)) / 2+8;    // "访客"2个字符
    //绘制文字
    Display_bold_characterX(FANGKE_text_x, FANGKE_text_y, "访客", TEXT_COLOR, TEXT_SIZE);
}

// 参数：x/y-点击坐标；返回值：1-车主，2-访客，0-未命中
int check_login(int x, int y) 
{
    // 检查是否点击车主图片/文字区域
    if (x >= CHEZHU_X && x <= CHEZHU_X + 100 + 100 && y >= CHEZHU_Y && y <= CHEZHU_Y + 100) 
    {
        return 1;
    }
    // 检查是否点击访客图片/文字区域
    else if (x >= FANGKE_X && x <= FANGKE_X + 100 + 100 && y >= FANGKE_Y && y <= FANGKE_Y + 100) 
    {
        return 2;
    }
    //未点击到指定区域
    else 
    {
        return 0;
    }
}

//读取密码文件
char *read_password(void)
{
    //以可读可写的方式打开当前路径下的密码文件
    int pas_fd = open("./password.txt",O_RDWR);
    if(pas_fd < 0)//文件打开失败
    {
        perror("open file failed");//打印具体的出错信息
        return NULL;
    }
    //计算原文件字节长度
    int len = lseek(pas_fd, 0, SEEK_END);
    //判断是否含有密密码
    if (len == 0)
    {
        printf("密码文件为空，请先设置初始密码\n");
    }
    //回到文件开头
    lseek(pas_fd, 0, SEEK_SET);
    //分配储存文件的空间
    char *buf=malloc(sizeof(char)*(len+1));
    if (buf == NULL)
    {
        perror("malloc failed");
        close(pas_fd);
        return NULL;
    }
    //初始化内存
    memset(buf, 0, len+1);  
    //将fd文件内容读取到buf
    read(pas_fd,buf,len);
    //关闭文件描述符
    close(pas_fd);
    //返回读取的密码
    return buf; 
    
}

// 绘制单个圆圈（圆心cx/cy，半径radius，is_black=1则黑色（已输入），0则白色（初始））
void draw_circle(int cx, int cy, int radius, int is_black)
{
    // 遍历屏幕Y轴（0~479）
    for (int i = 0; i < 480; i++) 
    {
        // 仅遍历圆圈覆盖的X范围
        int x_start = cx - radius;
        int x_end = cx + radius;
        
        // 确保X坐标在屏幕可视区（0~799）
        if (x_start < 0) x_start = 0;
        if (x_end >= 800) x_end = 799;

        // 遍历X轴
        for (int j = x_start; j <= x_end; j++) 
        {
            // 计算像素(j,i)到圆心(cx,cy)的距离平方
            int distance_sq = (cy - i) * (cy - i) + (cx - j) * (cx - j);
            
            // 像素在圆内（距离平方 ≤ 半径平方）
            if (distance_sq <= radius * radius) 
            {
                // 计算LCD显存索引
                int lcd_idx = (i * 800 + j) * 4;
                
                // 赋值黑白颜色
                if (is_black == 1) 
                {
                    // 黑色（已输入）
                    p[lcd_idx + 0] = 0;
                    p[lcd_idx + 1] = 0;
                    p[lcd_idx + 2] = 0;
                    p[lcd_idx + 3] = 0;
                } 
                else 
                {
                    // 白色（初始/未输入）
                    p[lcd_idx + 0] = 255;
                    p[lcd_idx + 1] = 255;
                    p[lcd_idx + 2] = 255;
                    p[lcd_idx + 3] = 0;
                }
            }
        }
    }
}

// 固定6个圆圈、半径5、间距20、起始坐标X=200,Y=100
// input_cnt 表示已输入的密码位数
void draw_pwd_circles(int input_cnt)
{
    // 固定参数，6个圆圈、半径5、间距20、起始X=300，Y=150
    int total_circles = 6;        // 总共6个圆圈
    int radius = 5;               // 圆圈半径5像素
    int gap = 20;                 // 圆圈间距20像素
    int start_x = 300;            // 第一个圆圈的圆心X
    int start_y = 150;            // 所有圆圈的圆心Y
    
    // 遍历6个圆圈（从左到右）
    for (int i = 0; i < total_circles; i++) 
    {
        // 计算第i个圆圈的圆心X：起始X + 索引*(直径+间距)
        int cx = start_x + i * (radius*2 + gap);
        int cy = start_y;

        // 输入了第i个（i < input_cnt）则变黑，否则白色
        if (i < input_cnt) 
        {
            draw_circle(cx, cy, radius, 1); // 黑色（已输入）
        } 
        else 
        {
            draw_circle(cx, cy, radius, 0); // 白色（未输入）
        }
    }
}

//密码验证
int yan_password(char* input_pwd)
{
    // 检查输入
    if (input_pwd == NULL)
    {
        printf("输入密码为空！\n");
        return -1;
    }
    // 读取文件中的正确密码
    char* correct_pwd = read_password();
    if (correct_pwd == NULL)
    {
        return -1;
    }
    int ret;
    // 比较密码
    if (strcmp(input_pwd, correct_pwd) == 0)
    {
        //通过返回1
        ret=1;
    }
    else
    {
        //不通过返回2
        ret=2;
    }
    // 释放动态分配的内存
    free(correct_pwd);
    //置空
    correct_pwd = NULL;
    //返回结果
    return ret;
}

//修改密码
int gai_password(const char* new_pwd)
{
    //判断输入密码的正确性
    if (new_pwd == NULL || strlen(new_pwd) != 6)
    {
        printf("please input 6 password\n");
        return -1;
    }

    // 以读写+截断模式打开文件（O_TRUNC：清空原有内容）
    int rd_fd = open("./password.txt", O_RDWR | O_CREAT | O_TRUNC, 0777);
    //判断是否打开成功
    if (rd_fd < 0)
    {
        perror("open password file failed");
        return -1;
    }
    // 写入新密码
    int wr_fd = write(rd_fd, new_pwd, strlen(new_pwd));
    if (wr_fd < 0)
    {
        perror("write new password failed");
        close(rd_fd);
        return -1;
    }
    //打印提示
    printf("password changed successfully\n");
    // 关闭文件
    close(rd_fd);
    return 0;
}

//显示密码输入界面
void show_pwd_input_ui(void) 
{
    // 显示数字按键（52*52）
    int btn_x, btn_y;
    char num_bmp_path[32];

    // 1-9按键（52*52）
    for (int i = 1; i <= 9; i++) 
    {
        //计算显示的x坐标
        btn_x = NUM_BTN_START_X + ((i-1)%3) * (NUM_BTN_SIZE + NUM_BTN_GAP);
        //计算显示的y坐标
        btn_y = NUM_BTN_START_Y + ((i-1)/3) * (NUM_BTN_SIZE + NUM_BTN_GAP);
        // 图片路径
        sprintf(num_bmp_path, "%s%d.bmp", NUM_BMP_PATH_PREFIX, i);
        // 显示按钮图片
        show_bmp(num_bmp_path, btn_x, btn_y, NUM_BTN_SIZE, NUM_BTN_SIZE);
    }

    // 0按键（52*52）
    btn_x = NUM_BTN_START_X + 1 * (NUM_BTN_SIZE + NUM_BTN_GAP);
    btn_y = NUM_BTN_START_Y + 3 * (NUM_BTN_SIZE + NUM_BTN_GAP);
    sprintf(num_bmp_path, "%s0.bmp", NUM_BMP_PATH_PREFIX);
    show_bmp(num_bmp_path, btn_x, btn_y, NUM_BTN_SIZE, NUM_BTN_SIZE);

    // 显示删除键（52*52）
    show_bmp(DEL_BMP_PATH, DEL_BTN_X, DEL_BTN_Y, NUM_BTN_SIZE, NUM_BTN_SIZE);

    // 初始化绘制6个空白圆圈
    draw_pwd_circles(0);
}

//判断点击按键
int get_click_num(int x, int y) 
{
    // 检查1-9按键
    //数字按键起始坐标
    for (int i = 1; i <= 9; i++)
    {
        // 计算第i个数字按键的左上角X坐标
        // (i-1)%3: 计算按键在当前行的列索引(0,1,2)
        // NUM_BTN_SIZE + NUM_BTN_GAP: 每个按键占据的总宽度(按钮宽度+间距)
        int btn_x = NUM_BTN_START_X + ((i-1)%3) * (NUM_BTN_SIZE + NUM_BTN_GAP);
        // 计算第i个数字按键的左上角Y坐标
        // (i-1)/3: 计算按键在第几行(0,1,2)
        int btn_y = NUM_BTN_START_Y + ((i-1)/3) * (NUM_BTN_SIZE + NUM_BTN_GAP);
        // 判断触摸点(x,y)是否在当前按键的矩形区域内
        if (x >= btn_x && x <= btn_x + NUM_BTN_SIZE &&
            y >= btn_y && y <= btn_y + NUM_BTN_SIZE) 
        {
            // 返回对应数字
            return i;
        }
    }

    // 检查0按键
    // 计算0按键的左上角X坐标：第二列(索引1)
    int btn_x0 = NUM_BTN_START_X + 1 * (NUM_BTN_SIZE + NUM_BTN_GAP);
    // 计算0按键的左上角Y坐标：第四行(索引3)
    int btn_y0 = NUM_BTN_START_Y + 3 * (NUM_BTN_SIZE + NUM_BTN_GAP);
     // 判断触摸点是否在0按键区域内
    if (x >= btn_x0 && x <= btn_x0 + NUM_BTN_SIZE &&
        y >= btn_y0 && y <= btn_y0 + NUM_BTN_SIZE) 
    {
        // 返回数字0
        return 0;
    }

    // 检查删除键
    if (x >= DEL_BTN_X && x <= DEL_BTN_X + NUM_BTN_SIZE &&
        y >= DEL_BTN_Y && y <= DEL_BTN_Y + NUM_BTN_SIZE) 
    {
        return 10; // 用10标识删除键
    }

    return -1; // 未命中
}

// 判断触摸屏输入的数字，并返回输入的密码字符串
char* input_pwd_by_touch(void) 
{
    // 存储6位数密码
    char* input_pwd = malloc(6 + 1);
    //清零
    memset(input_pwd, 0, 6 + 1);
    int input_len = 0; // 当前输入位数（0~6）

    while (1) 
    {
        // 更新圆圈：前input_len个变黑，剩下白（核心逻辑）
        draw_pwd_circles(input_len);

        // 获取触摸坐标
        int x, y;
        get_pos(&x, &y);

        // 判断点击的数字/删除键
        int num = get_click_num(x, y);
        if (num == -1) continue; // 未点到有效按键

        // 处理删除键（num=10标识删除键）
        if (num == 10) 
        {
            if (input_len > 0) 
            {
                // 输入长度减1，回退一位
                input_len--;                  // 输入长度减1
                input_pwd[input_len] = '\0';  // 清空最后一位
            }
            continue; 
        }

        // 拼接密码（数字键）
        // 判断是否输入满6位
        if (input_len < 6) 
        {
            //转换成ASCII码储存
            input_pwd[input_len++] = '0' + num;
        }

        // 满6位则退出输入
        if (input_len >= 6) 
        {
            break;
        }
    }
    // 返回输入的密码
    return input_pwd;;
}

// 判断左侧图标点击和是否点击设置
int check_left_icon_click(int x, int y) 
{
    // 检查是否点击设置图标
    if (x >= SHEZHI_X && x <= SHEZHI_X + SHEZHI_WIDTH &&
        y >= SHEZHI_Y && y <= SHEZHI_Y + SHEZHI_HEIGHT) 
    {
        return 6; // 返回6表示点击了设置图标
    }
    
    // 检查是否在左侧图标区域内
    if (x >= ZUOCE_X && x <= ZUOCE_X + ZUOCE_WIDTH && 
        y >= LEFT_ICON_START_Y && y <= LEFT_ICON_START_Y + LEFT_ICON_HEIGHT * LEFT_ICON_COUNT) 
    {
        // 计算点击的是第几个图标（按图标高度68计算）
        int icon_index = (y - LEFT_ICON_START_Y) / LEFT_ICON_HEIGHT;
        
        // 检查是否在有效的图标索引范围内
        if (icon_index >= 0 && icon_index < LEFT_ICON_COUNT) 
        {
            return icon_index; // 返回图标索引（0:主页, 1:音乐, 2:相册, 3:sos, 4:地图, 5:天气）
        }
    }
    return -1; // 未点击左侧图标或设置图标
}

// 验证车主密码进入主界面
void chezhu_pwd_flow(void) 
{
    int pwd_err_count = 0; // 后台记录密码错误次数
    // 清屏
    fill_background();
    // 错误次数小于3次
    while (pwd_err_count < 3) 
    {
        // 显示密码输入界面
        show_pwd_input_ui();

        // 触摸输入密码
        char* input_pwd = input_pwd_by_touch();
        if (!input_pwd) 
        { 
            printf("password input failed\n"); 
            break; 
        }

        // 验证密码
        int ret = yan_password(input_pwd);
        if (ret == 1) 
        {
            printf("password verified, enter owner mode\n");
            // 清屏，显示车主模式
            fill_background();
            // 在进入主界面前，获取一次天气数据
            update_weather_data();  // 下载天气JSON
            parse_weather_data();   // 解析到全局变量
            current_right_mode = 0; // 初始显示主界面
            // 清除提示（再次清屏或由show_main_func_ui覆盖）
            fill_background();

            //进入主功能界面
            show_main_func_ui();
            
            // 进入主界面触摸事件处理循环
            handle_main_func_touch();
            
            free(input_pwd);
            return; // 验证通过，进入车主模式
        } 
        else if (ret == 2) 
        {
            pwd_err_count++; // 后台错误次数+1
            printf("password wrong, surplus:%d\n", 3 - pwd_err_count);
            // 6位错误自动清零（清空圆圈）
            draw_pwd_circles(0);
            usleep(500000); // 短暂延时后重新输入
        } 
        else 
        {
            printf("password verify abnormal\n");
            free(input_pwd);
            break;
        }
        free(input_pwd);
    }

    // 错误次数超限，自动进入访客模式
    if (pwd_err_count >= 3) 
    {
        //打印提示
        printf("wrong password more than:%d, enter fangke mode\n", 3);
        //填充背景
        fill_background();
        //打印进入访客模式
        Display_bold_characterX(300, 200, "访客模式", TEXT_COLOR, TEXT_SIZE);
        //显示一秒
        usleep(1000000);
    }
}

// 提取歌曲名
char* get_song_name(const char* mp3_path) 
{
    //判断是否为空
    if (mp3_path==NULL)
    {
        return NULL;
    } 
    
    // 提取文件名,根据'/'最后出现的位置拆分
    const char* filename = strrchr(mp3_path, '/');
    // 有/分隔符则取/后部分（+1跳过/），无则直接使用原路径作为文件名
    filename = filename ? (filename + 1) : mp3_path;
    // 去掉.mp3后缀
    const char* suffix = strstr(filename, ".mp3");
    if (!suffix)
    {
        return strdup(filename);
    }
     // 计算纯歌曲名长度
    int name_len = suffix - filename;
    // 分配空间储存歌曲名
    char* song_name = malloc(name_len + 1);
    if (song_name) 
    {
        //复制名字
        strncpy(song_name, filename, name_len);
        //手动添加结束符
        song_name[name_len] = '\0';
    }
    //返回歌曲名
    return song_name;
}

// 获取歌曲显示名（包括歌曲名和歌手）
char* get_song_display_name(const char* mp3_path) 
{
    if (mp3_path == NULL)
        return NULL;
    
    // 获取英文歌曲名
    char* english_name = get_song_name(mp3_path);
    // 判断是否成功
    if (english_name == NULL)
    {
        return NULL;
    }

    // 在映射表中查找对应的中文名称
    for (int i = 0; song_name_map[i].english_name != NULL; i++) 
    {
        //对比名字
        if (strcmp(english_name, song_name_map[i].english_name) == 0) 
        {
            free(english_name);
            //返回对应的中文名
            return strdup(song_name_map[i].chinese_name);  // 返回中文名称
        }
    }
    
    // 如果没有找到映射，返回英文名
    return english_name;
}

// 获取歌曲对应的图片路径
char* get_song_image_path(const char* mp3_path) 
{
    // 判断路径是否为空
    if (mp3_path == NULL)
    {
        return NULL;
    }
    // 提取文件名，找到最后一个'/'的位置
    const char* filename = strrchr(mp3_path, '/');
    // 如果有'/'，取它之后的部分；否则就取完整路径
    filename = filename ? (filename + 1) : mp3_path;
    
    // 去掉.mp3后缀
    const char* suffix = strstr(filename, ".mp3");
    // 如果没有找到.mp3后缀，证明不是mp3文件
    if (!suffix)
        return NULL;
    // 计算纯文件名长度（不包含.mp3）
    int name_len = suffix - filename;
    // 分配空间：./feng_music/ + 歌曲名 + .bmp + 结束符
    char* image_path = malloc(256);
     // 内存分配失败
    if (!image_path)
        return NULL;
    // 初始化为全0
    memset(image_path, 0, 256);
    
    // 构建图片路径：./feng_music/歌曲名.bmp
    strncpy(image_path, "./feng_music/", 13); // 复制目录前缀
    strncat(image_path, filename, name_len);// 添加歌曲名（不含.mp3
    strcat(image_path, ".bmp");             // 添加.bmp后缀
    // 返回完整文件路径
    return image_path;
}

// 显示歌曲列表界面
void show_song_list(void)
{
    // 清空右侧区域
    show_bmp(GONGBEI_BMP_PATH, MUSIC_X, MUSIC_Y, MUSIC_WIDTH, MUSIC_HEIGHT);
    
    // 显示歌曲列表标题
    Display_characterX(SONG_LIST_X + 200, SONG_LIST_Y - 20, "歌曲列表", 0xFFFFFFFF, 2);
    
    // 显示翻页提示
    char page_info[50];
    // 总页数计算公式（向上取整）：
    // 例如：11首歌，每页6首 → (11+6-1)/6 = 16/6 = 2.66 → 2页
    int total_pages = (music_count + SONGS_PER_PAGE - 1) / SONGS_PER_PAGE;
    // 当前页码计算
    // 例如：song_list_start=6, SONGS_PER_PAGE=6 → 6/6+1 = 2页
    int current_page = song_list_start / SONGS_PER_PAGE + 1;
    // 显示
    if (total_pages > 0) 
    {
        snprintf(page_info, sizeof(page_info), "第%d/%d页", current_page, total_pages);
        Display_characterX(SONG_LIST_X + 400, SONG_LIST_Y - 10, page_info, 0xFFFFFFFF, 1);
    }
    
    // 计算当前页可以显示的歌曲数量
    int end_idx = song_list_start + SONGS_PER_PAGE;
    if (end_idx > music_count) 
    {
        end_idx = music_count;  // 最后一页可能不满6首
    }
    
    // 显示歌曲列表
    for (int i = song_list_start; i < end_idx; i++) 
    {
        //歌曲列表第一首显示的y坐标位置，起始Y + 相对位置×行高
        int y_pos = SONG_LIST_Y + (i - song_list_start) * SONG_ITEM_HEIGHT+20;
        
        // 获取歌曲自定义显示名
        char* display_name = get_song_display_name(music_paths[i]);
        // 如果存在歌手
        if (display_name) 
        {
            // 如果是当前播放的歌曲，用红色显示
            int color = (i == current_music_idx) ? 0xFFFF0000 : 0xFFFFFFFF;
            
            // 只显示歌曲名（第一行）
            char* song_name = strtok(display_name, "\n");
            // 如果存在歌曲
            if (song_name) 
            {
                char item_text[256];
                // 添加序号显示，同时添加一个空格作为点击保护区域
                snprintf(item_text, sizeof(item_text), "  %02d. %s", i + 1, song_name);
                // 显示歌曲
                Display_characterX(SONG_LIST_X, y_pos, item_text, color, 1);
            }
            
            free(display_name);
        } else 
        {
            // 显示默认信息，获取不到显示名时
            char item_text[256];
            snprintf(item_text, sizeof(item_text), "  %02d. 未知歌曲", i + 1);
            int color = (i == current_music_idx) ? 0xFFFF0000 : 0xFFFFFFFF;
            Display_characterX(SONG_LIST_X, y_pos, item_text, color, 1);
        }
    }
    
    // 显示操作提示
    int tips_y = SONG_LIST_Y + SONGS_PER_PAGE * SONG_ITEM_HEIGHT + 20;
    Display_characterX(SONG_LIST_X, tips_y, "点击歌曲选择，上下滑动翻页", 0xFFFFFFFF, 1);
    Display_characterX(SONG_LIST_X + 400, tips_y + 20, "返回音乐界面", 0xFFFFFFFF, 1);
    
}

// 显示音乐功能界面
void show_music_ui(void) 
{
    // 如果是在歌曲列表模式，显示歌曲列表
    if (song_list_mode == 1) 
    {
        show_song_list();
        return;
    }
    
    // 1. 显示音乐主图
    show_bmp(MUSIC_BMP_PATH, MUSIC_X, MUSIC_Y, MUSIC_WIDTH, MUSIC_HEIGHT);
    
    // 2. 在左侧显示歌曲图片（位置与youxia.bmp相同）
    if (music_count > 0 && current_music_idx < music_count) 
    {
        char* image_path = get_song_image_path(music_paths[current_music_idx]);
        // 显示200x200的歌曲图片
        show_bmp(image_path, YINBEI_X, YINBEI_Y, 200, 200);
    }
    
    // 3. 在右侧中键部分显示歌曲名和歌手（支持换行）
    if (music_count > 0 && current_music_idx < music_count) 
    {
        char* display_name = get_song_display_name(music_paths[current_music_idx]);
        if (display_name) 
        {
            // 分割字符串，按换行符分割
            char* song_name = strtok(display_name, "\n");  // 第一行：歌曲名
            char* singer_name = NULL;
            
            // 获取歌手名（如果有的话）
            singer_name = strtok(NULL, "\n");
            
            // 计算显示位置
            int text_x = MUSIC_X + MUSIC_WIDTH/2 - (strlen(song_name) * 8 * SONG_NAME_SIZE)/2;
            int text_y = MUSIC_Y + MUSIC_HEIGHT/3;
            
            // 显示歌曲名
            if (song_name) 
            {
                Display_characterX(text_x, text_y, song_name, SONG_NAME_COLOR, SONG_NAME_SIZE);
            }
            
            // 显示歌手名（如果有的话）
            if (singer_name) 
            {
                int singer_text_x = MUSIC_X + MUSIC_WIDTH/2 - (strlen(singer_name) * 8 * SONG_NAME_SIZE)/2;
                int singer_text_y = text_y + 30;  // 下移30像素
                Display_characterX(singer_text_x, singer_text_y, singer_name, SONG_NAME_COLOR, SONG_NAME_SIZE);
            }
            
            free(display_name);
        }
    }
    
    // 4. 显示播放/暂停按钮（根据状态切换）
    const char* play_btn_path = (play_status == 1) ? TINGZHI_BMP_PATH : BOFANG_BMP_PATH;
    show_bmp(play_btn_path, PLAY_BTN_X, MUSIC_FUNC_BAR_Y, PLAY_BTN_W, PLAY_BTN_H);
}


// 读取当前路径music目录下的所有mp3文件（仿照图片目录读取）
void open_music(void) 
{
    //打开音乐目录
    DIR *dir = opendir("./music");
    //判断是否为空
    if (dir == NULL) 
    {
        perror("opendir ./music failed");
        return;
    }
    struct dirent *entry;
    music_count = 0;
    //循环读取
    while ((entry = readdir(dir)) != NULL) 
    {
        if (strstr(entry->d_name, ".mp3") != NULL) 
        {
            // 拼接路径
            sprintf(music_paths[music_count], "./music/%s", entry->d_name);
            music_count++;
        }
    }
    closedir(dir);
}

// 播放指定索引的音乐（自动终止之前的播放进程）
void play_music(int idx) 
{
    if (idx < 0 || idx >= music_count) 
    {
        printf("music index invalid!\n");
        return;
    }
    // current_music_idx：当前播放歌曲索引
    current_music_idx = idx;
    
    // 【关键】先终止 mplayer (视频) 和 madplay (旧音乐进程)
    system("killall -9 mplayer > /dev/null 2>&1");
    system("killall -9 madplay > /dev/null 2>&1");
    usleep(100000);  
    
    char cmd[256];
    sprintf(cmd, "madplay \"%s\" &", music_paths[idx]);
    system(cmd);
    // 标记为"播放中"
    play_status = 1;  
    
    if (current_right_mode == 0 || current_right_mode == 2) 
    {
        show_main_func_ui();
    }
}

// 暂停当前音乐
void pause_music(void) 
{
    system("killall -STOP madplay");
    play_status = 2;  // 标记为"暂停中"
    
    // 刷新界面以同步状态
    if (current_right_mode == 0 || current_right_mode == 2) {
        show_main_func_ui();
    }
}

// 继续播放暂停的音乐
void resume_music(void) 
{
    system("killall -CONT madplay");
    play_status = 1;  // 标记回"播放中"
    
    // 刷新界面以同步状态，在模式0或2时才刷新界面
    if (current_right_mode == 0 || current_right_mode == 2) {
        show_main_func_ui();
    }
}

// 读取zaopian目录下的bmp图片
void open_pic_dir(void) 
{
    // 打开照片路径
    DIR *dir = opendir(PIC_DIR_PATH);
    // 判断是否打开成功
    if (dir == NULL) 
    {
        perror("opendir ./zaopian failed");
        return;
    }
    struct dirent *entry;
    pic_count = 0;
    // 循环读取照片
    while ((entry = readdir(dir)) != NULL) 
    {
        if (strstr(entry->d_name, ".bmp") != NULL) 
        {
            // 拼接路径
            sprintf(pic_paths[pic_count], "%s/%s", PIC_DIR_PATH, entry->d_name);
            pic_count++;
        }
    }
    //关闭文件
    closedir(dir);
}

// 读取shipin目录下的视频文件
void open_video_dir(void) 
{
    // 打开视频路径
    DIR *dir = opendir(VIDEO_DIR_PATH);
    if (dir == NULL) 
    {
        perror("opendir ./shipin failed");
        return;
    }
    struct dirent *entry;
    video_count = 0;
    while ((entry = readdir(dir)) != NULL) 
    {
        if (strstr(entry->d_name, ".avi") != NULL) 
        {
            // 拼接视频路径
            sprintf(video_paths[video_count], "%s/%s", VIDEO_DIR_PATH, entry->d_name);
            video_count++;
        }
    }
    closedir(dir);
}

// 显示相册主界面（图片/视频按钮）
void show_album_main_ui(void) 
{
    // 显示gongbei背景
    show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    
    // 显示图片按钮
    show_bmp(TUPIAN_BMP_PATH, TUPIAN_BTN_X, TUPIAN_BTN_Y, TUPIAN_BTN_WIDTH, TUPIAN_BTN_HEIGHT);
    // 显示视频按钮
    show_bmp(SHIPIN_BMP_PATH, SHIPIN_BTN_X, SHIPIN_BTN_Y, SHIPIN_BTN_WIDTH, SHIPIN_BTN_HEIGHT);
    
    // 显示文字提示
    Display_bold_characterX(TUPIAN_BTN_X + 40, TUPIAN_BTN_Y + 170, "图片", TEXT_COLOR, 1);
    Display_bold_characterX(SHIPIN_BTN_X + 40, SHIPIN_BTN_Y + 170, "视频", TEXT_COLOR, 1);
}

// 视频重置函数：停止播放、重置索引、清空显示、重置状态
void video_reset(void)
{
    // 停止mplayer视频进程
    system("killall -KILL mplayer > /dev/null 2>&1");
    // 等待100ms确保进程完全终止
    usleep(100000);
    
    // 重置视频索引和播放状态（复用原有全局变量）
    current_video_idx = 0;
    video_play_status = 0;
    
    // 清空视频显示区域（重绘gongbei背景）
    if (current_right_mode == 3 && album_sub_mode == 2) {
        show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    }
}

// 图片点击界面
void show_pic_browse_ui(void) 
{
    // 显示gongbei背景
    show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    
    // 显示当前图片
    if (pic_count > 0 && current_pic_idx < pic_count) 
    {
        show_bmp(pic_paths[current_pic_idx], MEDIA_DISPLAY_X, MEDIA_DISPLAY_Y, 
                MEDIA_DISPLAY_WIDTH, MEDIA_DISPLAY_HEIGHT);
    }
    else
    {
        // 无图片提示
        Display_bold_characterX(MEDIA_DISPLAY_X + 100, MEDIA_DISPLAY_Y + 150, "暂无图片", TEXT_COLOR, 2);
    }
    
    // 显示操作提示（统一布局）
    // 后退区域提示
    Display_bold_characterX(GONGBEI_X + 50, GONGBEI_Y + 350, "上一张", TEXT_COLOR, 1);
    
    // 快进区域提示
    Display_bold_characterX(GONGBEI_X + GONGBEI_WIDTH - 100, GONGBEI_Y + 350, "下一张", TEXT_COLOR, 1);
    
    // 返回相册提示（与视频界面位置一致）
    Display_bold_characterX(GONGBEI_X + GONGBEI_WIDTH/2 - 40, GONGBEI_Y + GONGBEI_HEIGHT - 30, "返回相册", TEXT_COLOR, 1);
}

// 获取视频时长（通过mplayer -identify命令）
double get_video_duration_cmd(const char* filepath)
{
    char cmd[512];
    char buf[128];
    double duration = 0.0;
    // 命令构造：mplayer -identify -frames 0 "视频文件"
    // -identify: 输出视频的详细技术信息
    // -frames 0: 不播放视频，只解析文件头信息
    // 2>/dev/null: 丢弃错误输出
    // 构建命令：静默运行mplayer获取文件信息
    sprintf(cmd, "mplayer -identify -frames 0 \"%s\" 2>/dev/null | grep ID_LENGTH", filepath);
    
    // popen: 创建管道，执行命令并返回文件指针
    // "r": 读取模式（读取命令的输出）
    FILE *fp = popen(cmd, "r");
    if (fp != NULL)
    {
        // 判断是否成功读取到一行数据
        if (fgets(buf, sizeof(buf), fp) != NULL)
        {
            // 从字符串中提取浮点数到 duration 变量
            // %lf: 匹配双精度浮点数
            sscanf(buf, "ID_LENGTH=%lf", &duration);
        }
        pclose(fp);
    }
    // 返回视频时长
    return duration;
}

//获取视频播放界面
void show_video_play_ui(void) 
{
    // 显示gongbei背景
    show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    
    // 创建管道，连接进程的数据流
    system("mkfifo /tmp/mplayer_fifo 2>/dev/null");
    
    if (video_count > 0 && current_video_idx < video_count) 
    {
        // 1. 彻底杀死所有音频进程，防止设备占用
        system("killall -9 madplay > /dev/null 2>&1");
        system("killall -9 mplayer > /dev/null 2>&1");
        usleep(200000); // 等待资源释放

        // 2. 强制拉满系统所有音频通道音量
        system("amixer cset numid=1 127 > /dev/null 2>&1");  // Realtek声卡
        system("amixer set Master 100% unmute > /dev/null 2>&1"); // 主音量
        system("amixer set Speaker 100% unmute > /dev/null 2>&1");// 扬声器
        system("amixer set Headphone 100% unmute > /dev/null 2>&1");// 耳机
        system("amixer set PCM 100% unmute > /dev/null 2>&1");// PCM通道

        // 3. 获取视频时长
        total_video_duration = get_video_duration_cmd(video_paths[current_video_idx]);
        // 当前播放的时长
        current_video_pos = 0.0; 

        // 4.构建mplayer启动命令
        char cmd[1024];
        
        // 参数详解：
       // 1. -ao oss : 使用 OSS 音频驱动（GEC6818常用），解决 ALSA 报错
        // 2. 去掉 -volume 100 : 避免 unknown option 错误
        // 3. -vo fbdev : 确保有画面
        sprintf(cmd, "mplayer -slave -quiet -input file=/tmp/mplayer_fifo "
                     "-vo fbdev -ao oss -framedrop "  
                     "-vf scale=%d:%d -zoom -x %d -y %d "
                     "-geometry %d:%d \"%s\" &",
                     MEDIA_DISPLAY_WIDTH, MEDIA_DISPLAY_HEIGHT, // 缩放尺寸
                     MEDIA_DISPLAY_WIDTH, MEDIA_DISPLAY_HEIGHT, // 显示尺寸
                     MEDIA_DISPLAY_X, MEDIA_DISPLAY_Y,          // 显示位置
                     video_paths[current_video_idx]);           // 视频文件路径
        
        printf("Executing Video CMD: %s\n", cmd);
        // 启动播放
        system(cmd);
         // 设置状态为"播放中"
        video_play_status = 1; 
        
        // 显示视频名称
        char* video_name = get_song_name(video_paths[current_video_idx]);
        if (video_name) 
        {
            Display_bold_characterX(MEDIA_DISPLAY_X, MEDIA_DISPLAY_Y - 30, video_name, TEXT_COLOR, 1);
            free(video_name);
        }
    }
    else
    {
        Display_bold_characterX(MEDIA_DISPLAY_X + 100, MEDIA_DISPLAY_Y + 150, "暂无视频", TEXT_COLOR, 2);
    }
    
    // 绘制底部控制栏
    int tips_y = VIDEO_CTRL_Y + 40;
    
    // 1. 上一部 (左下)
    Display_bold_characterX(VID_BTN_PREV_FILE_X + 20, VIDEO_CTRL_Y + 40, "|<< 上一部", TEXT_COLOR, 1);
    
    // 2. 下一部 (右下)
    Display_bold_characterX(VID_BTN_NEXT_FILE_X + 10, VIDEO_CTRL_Y + 40, "下一部 >>", TEXT_COLOR, 1);
    
    // 3. 返回按钮 (底部居中)
    int back_y = GONGBEI_Y + GONGBEI_HEIGHT - 30; // 保持不变或根据需要微调
    Display_bold_characterX(GONGBEI_X + GONGBEI_WIDTH/2 - 40, back_y, "返回相册", 0xFFFFFFFF, 1);
    
    // 4. 播放/暂停 (屏幕正中心)
    const char* play_btn_path = (video_play_status == 1) ? "./tubiao/tingzhi.bmp" : "./tubiao/bofang.bmp";
    show_bmp(play_btn_path, VIDEO_PLAY_BTN_X, VIDEO_PLAY_BTN_Y, VIDEO_PLAY_BTN_W, VIDEO_PLAY_BTN_H);

    // 5. 后退键 (左侧，与上一部左对齐，与播放键Y对齐)
    Display_bold_characterX(VID_REWIND_X, VID_REWIND_Y + 20, "<< -10s", TEXT_COLOR, 1);

    // 6. 快进键 (右侧，与下一部对齐，与播放键Y对齐)
    Display_bold_characterX(VID_FORWARD_X + 50, VID_FORWARD_Y + 20, "+10s >>", TEXT_COLOR, 1);
}

// 读取BMP数据到内存 
unsigned char* read_bmp_data(const char *bmp_path, int width, int height) 
{
    int fd = open(bmp_path, O_RDONLY);
    if (fd < 0) return NULL;
    
    // 跳过54字节头
    lseek(fd, 54, SEEK_SET);
    
    // 计算每行字节数 (BMP通常是4字节对齐)
    // 与操作清除最后2位，实现向下对齐到4的倍数
    int row_padded = (width * 3 + 3) & (~3);
    // 总数据大小
    int size = row_padded * height;
    
    unsigned char *buf = malloc(size);
    if (buf) 
    {
        read(fd, buf, size);
    }
    close(fd);
    return buf;
}

// 图片切换过渡动画 
// prev_idx: 当前显示的图片索引
// next_idx: 即将显示的图片索引
// slide_dir: 滑动方向 (UP, DOWN, LEFT, RIGHT)
void show_pic_transition(int prev_idx, int next_idx, int slide_dir) 
{
    // 1. 加载两张图片的数据
    // 旧图片
    unsigned char *old_img = read_bmp_data(pic_paths[prev_idx], MEDIA_DISPLAY_WIDTH, MEDIA_DISPLAY_HEIGHT);
    // 新图片
    unsigned char *new_img = read_bmp_data(pic_paths[next_idx], MEDIA_DISPLAY_WIDTH, MEDIA_DISPLAY_HEIGHT);
    // 检查两张图片是否都成功加载
    if (!old_img || !new_img) 
    {
        if(old_img) free(old_img);
        if(new_img) free(new_img);
        return;
    }

    int w = MEDIA_DISPLAY_WIDTH;  // 400
    int h = MEDIA_DISPLAY_HEIGHT; // 300
    int sx = MEDIA_DISPLAY_X;     // 100 (屏幕显示起始X)
    int sy = MEDIA_DISPLAY_Y;     // 40  (屏幕显示起始Y)
    
    // 动画参数
    int step_size = 40;           // 步长，每次移动的像素
    int limit = (slide_dir == LEFT || slide_dir == RIGHT) ? w : h;
    
    // 2. 动画循环
    // offset：动画进度偏移量，从0开始
    // offset <= limit：一直执行到完全覆盖
    // offset += step_size：每次增加40像素进度
    for (int offset = 0; offset <= limit; offset += step_size) 
    {
        for (int y = 0; y < h; y++) {
            // BMP坐标转换 (垂直翻转)
            int bmp_y = h - 1 - y; 
            int screen_y = sy + y;
            
            // 计算行偏移
            int lcd_row_idx = screen_y * 800 * 4;
            int bmp_row_pad = (w * 3 + 3) & (~3);
            // 计算BMP行索引
            int bmp_row_idx = bmp_y * bmp_row_pad;
            // 遍历行内所有像素（X轴）
            for (int x = 0; x < w; x++) 
            {
                // 计算像素在屏幕上的实际X坐标
                int screen_x = sx + x;
                int lcd_idx = lcd_row_idx + screen_x * 4;
                int bmp_idx = bmp_row_idx + x * 3;
                
                unsigned char *src = old_img; // 默认显示旧图
                
                // 根据方向决定显示新图的像素区域
                if (slide_dir == RIGHT) { // 向右滑：新图从左边进入 (x < offset)
                    if (x < offset) src = new_img;  //左侧offset宽度的区域显示新图，右侧显示旧图
                } else if (slide_dir == LEFT) { // 向左滑：新图从右边进入
                    if (x >= w - offset) src = new_img;  // 右侧offset宽度的区域显示新图，左侧显示旧图
                } else if (slide_dir == DOWN) { // 下滑：新图从上边进入
                    if (y < offset) src = new_img; // 顶部offset高度的区域显示新图，底部显示旧图
                } else if (slide_dir == UP) {   // 上滑：新图从下边进入
                    if (y >= h - offset) src = new_img;  // 底部offset高度的区域显示新图，顶部显示旧图
                }

                // 写入显存 (p是全局映射指针)
                p[lcd_idx + 0] = src[bmp_idx + 0]; // B
                p[lcd_idx + 1] = src[bmp_idx + 1]; // G
                p[lcd_idx + 2] = src[bmp_idx + 2]; // R
                p[lcd_idx + 3] = 0;
            }
        }
    }

    // 释放内存
    free(old_img);
    free(new_img);
}

// 处理图片/视频滑动事件
int handle_media_slide(int slide_result) 
{
    // album_sub_mode：相册子模式全局变量
    //0：相册主界面（图片/视频选择）
    //1：图片浏览模式
    //2：视频播放模式
    if (album_sub_mode == 1) // 图片浏览模式
    {
        // 保存当前索引
        int old_idx = current_pic_idx;
        // 初始化为-1，表示未确定新索引
        int new_idx = -1;
        // 右滑/下滑 → 上一张
        if (slide_result == RIGHT || slide_result == DOWN) 
        {
            if (pic_count > 0) 
            {
                // 计算新索引
                new_idx = (current_pic_idx - 1 + pic_count) % pic_count;
                
                // 调用动画：传入旧索引、新索引和滑动方向
                show_pic_transition(old_idx, new_idx, slide_result);
                
                // 更新当前索引
                current_pic_idx = new_idx;
            }
            return 1;
        }
        // 左滑/上滑 → 下一张
        else if (slide_result == LEFT || slide_result == UP) 
        {
            if (pic_count > 0) 
            {
                // 计算新索引
                new_idx = (current_pic_idx + 1) % pic_count;
                
                // 调用动画
                show_pic_transition(old_idx, new_idx, slide_result);
                
                // 更新当前索引
                current_pic_idx = new_idx;
            }
            return 1;
        }
    }
    // 视频播放下的滑动处理 
    else if (album_sub_mode == 2) 
    {
        if (slide_result == RIGHT || slide_result == DOWN) 
        {
            if (video_count > 0) 
            {
                // 计算新索引（环形计算，与图片相同）
                current_video_idx = (current_video_idx - 1 + video_count) % video_count;
                // 重新初始化播放器
                show_video_play_ui();
            }
            return 1;
        }
        else if (slide_result == LEFT || slide_result == UP) 
        {
            if (video_count > 0) 
            {
                current_video_idx = (current_video_idx + 1) % video_count;
                show_video_play_ui();
            }
            return 1;
        }
    }
    return 0;
}

//视频/相册触摸处理函数 
int handle_album_touch(int x, int y) 
{
    // 获取滑动事件
    int slide_result = get_slide(&x, &y);
    if (slide_result != -1) 
    {
        // 调用滑动函数
        return handle_media_slide(slide_result);
    }
    
    // 处理点击事件
    if (album_sub_mode == 0) // 相册主界面
    {
        // 图片/视频按钮点击
        if (x >= TUPIAN_BTN_X && x <= TUPIAN_BTN_X + TUPIAN_BTN_WIDTH &&
            y >= TUPIAN_BTN_Y && y <= TUPIAN_BTN_Y + TUPIAN_BTN_HEIGHT) 
        {
            // 重置视频播放器状态
            video_reset();
            // 切换状态到图片模式
            album_sub_mode = 1;
            // 重置图片索引从第一张开始
            current_pic_idx = 0;
            // 读取图片目录下文件列表
            open_pic_dir();
            // 显示图片界面
            show_pic_browse_ui();
            return 1;
        }
        else if (x >= SHIPIN_BTN_X && x <= SHIPIN_BTN_X + SHIPIN_BTN_WIDTH &&
                 y >= SHIPIN_BTN_Y && y <= SHIPIN_BTN_Y + SHIPIN_BTN_HEIGHT) 
        {
            // 切换状态到视频模式
            album_sub_mode = 2;
            // 重置视频索引
            current_video_idx = 0;
            // 读取视频文件列表
            open_video_dir();
            // 显示视频界面
            show_video_play_ui();
            return 1;
        }
    }
    else // 图片或视频模式
    {
        // 扩大判定范围：只要点击了功能区大图的底部50像素区域且居中
        if (y >= GONGBEI_Y + GONGBEI_HEIGHT - 50 && 
            x >= GONGBEI_X + 200 && x <= GONGBEI_X + 400) // 这里的X范围大概在中间
        {
            // 如果是从视频模式返回，需要停止播放器
            if (album_sub_mode == 2) 
            {
                // 发送kill命令给mplayer
                video_reset();
            }
            // 状态切回主入口模式
            album_sub_mode = 0; 
            // 显示入口界面
            show_album_main_ui();
            return 1;
        }
        
        // 图片模式
        if (album_sub_mode == 1) 
        {
            // 图片切换逻辑，(屏幕左1/3) -> 上一张
             if (x >= GONGBEI_X && x <= GONGBEI_X + GONGBEI_WIDTH/3) 
            {
                if (pic_count > 0) 
                {
                    current_pic_idx = (current_pic_idx - 1 + pic_count) % pic_count;
                    show_pic_browse_ui();
                }
                return 1;
            }
            // 点击右侧区域 (屏幕右1/3) -> 下一张
            else if (x >= GONGBEI_X + 2*GONGBEI_WIDTH/3 && x <= GONGBEI_X + GONGBEI_WIDTH) 
            {
                if (pic_count > 0) 
                {
                    current_pic_idx = (current_pic_idx + 1) % pic_count;
                    show_pic_browse_ui();
                }
                return 1;
            }
        }
        // 视频模式控制逻辑
        else if (album_sub_mode == 2) 
        {
            // 1. 中间：播放/暂停按钮 (保持不变)
            if (x >= VIDEO_PLAY_BTN_X && x <= VIDEO_PLAY_BTN_X + VIDEO_PLAY_BTN_W &&
                y >= VIDEO_PLAY_BTN_Y && y <= VIDEO_PLAY_BTN_Y + VIDEO_PLAY_BTN_H)
            {
                // 向后台mplayer发送暂停命令(pause命令通常是toggle效果，即暂停变播放，播放变暂停
                send_mplayer_command("pause");
                // 更新程序内部记录的播放状态并切换图标
                if (video_play_status == 1) 
                {
                    video_play_status = 2; // 暂停
                     // 显示“播放”图标
                     show_bmp("./tubiao/bofang.bmp", 
                              VIDEO_PLAY_BTN_X, VIDEO_PLAY_BTN_Y, 
                              VIDEO_PLAY_BTN_W, VIDEO_PLAY_BTN_H);
                }
                else 
                {
                    video_play_status = 1; // 播放
                    // 显示“停止/暂停”图标
                    show_bmp("./tubiao/tingzhi.bmp", 
                              VIDEO_PLAY_BTN_X, VIDEO_PLAY_BTN_Y, 
                              VIDEO_PLAY_BTN_W, VIDEO_PLAY_BTN_H);
                }
                return 1;
            }
            
            // 2. 左侧中部：后退键 
            else if (x >= VID_REWIND_X && x <= VID_REWIND_X + 100 &&
                     y >= VID_REWIND_Y && y <= VID_REWIND_Y + 80)
            {
                printf("Rewind Clicked\n"); // 调试信息
                current_video_pos -= 10.0;
                if (current_video_pos < 0) 
                {
                    current_video_pos = 0;
                    // seek到绝对位置0秒
                    send_mplayer_command("seek 0 1");
                } 
                else 
                {
                    // 相对当前位置倒退10秒
                    send_mplayer_command("seek -10 0"); 
                }
                return 1;
            }

            // 3. 右侧中部：快进键 (移出底部栏判断，独立判断)
            else if (x >= VID_FORWARD_X && x <= VID_FORWARD_X + 100 &&
                     y >= VID_FORWARD_Y && y <= VID_FORWARD_Y + 80)
            {
                printf("Forward Clicked\n"); // 调试信息
                current_video_pos += 10.0;// 当前位置增加10秒
                // ：如果快进后距离视频结束不到2秒
                if (current_video_pos >= total_video_duration - 2.0) 
                {
                    // 自动切换到下一个视频
                    if (video_count > 0) 
                    {
                        // 计算下一个视频索引：(current + 1) % total
                        current_video_idx = (current_video_idx + 1) % video_count;
                        show_video_play_ui(); // 重新初始化播放器
                    }
                } else {
                    // 相对当前位置前进10秒
                    send_mplayer_command("seek +10 0");
                }
                return 1;
            }

            // 4. 底部栏：上一部/下一部 
            else if (y >= VIDEO_CTRL_Y && y <= VIDEO_CTRL_Y + VIDEO_CTRL_H)
            {
                // 点击上一部 -> 上一部视频
                if (x >= VID_BTN_PREV_FILE_X && x < VID_BTN_REWIND_X + VIDEO_BTN_WIDTH)
                {
                    if (video_count > 0) {
                        current_video_idx = (current_video_idx - 1 + video_count) % video_count;
                        show_video_play_ui();
                    }
                    return 1;
                }
                // 点击下一部 -> 下一部视频
                else if (x >= VID_BTN_NEXT_FILE_X && x < GONGBEI_X + GONGBEI_WIDTH)
                {
                    if (video_count > 0) {
                        current_video_idx = (current_video_idx + 1) % video_count;
                        show_video_play_ui();
                    }
                    return 1;
                }
            }
        }
    }
    // 未匹配到任何按钮
    return 0;
}

// 【辅助】非阻塞检测触摸屏是否有输入
// 返回值：1-有触摸点击，0-无
//允许SOS报警期间用户随时停止
//确保系统不会因等待输入而卡死
int check_touch_input(void)
{
    // 时间结构体，用于设置超时
    struct timeval tv;
    // 文件描述符集合，用于select监听
    fd_set fds;
    // touch_fd：全局变量，触摸屏设备文件描述符
    if (touch_fd < 0) return 0;
    // 将集合所有位清零
    FD_ZERO(&fds);
    // 将touch_fd对应的位设为1
    FD_SET(touch_fd, &fds);

    // 设置超时为0，即立即返回，只查询状态不等待
    tv.tv_sec = 0; // 秒数为0
    tv.tv_usec = 0;// 微秒数为0
    /*
    select(
    nfds,           // 要检查的最大文件描述符+1 (touch_fd + 1)
    readfds,        // 检查是否有数据可读 (&fds)
    writefds,       // 检查是否可写 (NULL，不检查)
    exceptfds,      // 检查异常 (NULL，不检查)
    timeout         // 超时时间 (&tv，0表示立即返回)
    );
    */
    int ret = select(touch_fd + 1, &fds, NULL, NULL, &tv);
    
    if (ret > 0) {
        // 检测到输入，读取并丢弃数据（清空缓冲区）
        struct input_event buf;
        read(touch_fd, &buf, sizeof(buf));
        return 1; // 有触摸
    }
    return 0;
}


// 停止SOS报警
void stop_sos(void)
{
    is_sos_running = 0; // 清除运行标志
    
    // 打开蜂鸣器设备
    int fd = open("/dev/beep", O_RDWR);
    if(fd >= 0) 
    {
        // 【核心修改】
        // 尝试两种常见的驱动关闭指令，确保有源蜂鸣器停止
        // 1. 常见驱动关闭命令
        ioctl(fd, 1, 1); 
        // 2. 备选关闭命令
        ioctl(fd, 0, 0); 
        
        close(fd);
    }
    printf("SOS Stopped Manually.\n");
}

// 蜂鸣器函数
void buzzer_beep(int seconds) 
{
    // 判断是否停止
    if(is_sos_running == 0) return;
    // 打开蜂鸣器设备
    int fd = open("/dev/beep", O_RDWR);
    if(fd < 0) 
    {
        printf("Beep Open Failed, Simulating...\n");
    } else {
        // 开启蜂鸣器 (命令0，参数1表示开启)
        ioctl(fd, 0, 1); 
    }
    // 将总时间切分为多个 50ms 的片段
    // 比如 1秒 = 20 个 50ms
    int steps = seconds * 20;
    
    for(int i = 0; i < steps; i++) 
    {
        // 1. 检查全局停止标志
        if(is_sos_running == 0) break;

        // 2. 使用 select 实现 "可被中断的延时"
        fd_set fds;
        FD_ZERO(&fds);
        // 监听触摸屏
        FD_SET(touch_fd, &fds);
        
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 50000; // 等待 50ms
        
        // select 会阻塞等待 50ms，或者直到有触摸数据
        int ret = select(touch_fd + 1, &fds, NULL, NULL, &tv);
        
        if (ret > 0) 
        {
            // 返回值大于0说明有触摸输入！立即停止！
            struct input_event buf;
            read(touch_fd, &buf, sizeof(buf)); // 消耗掉数据
            stop_sos(); // 调用停止函数
            break;      // 跳出循环
        }
    }

    // 退出函数前确保关闭蜂鸣器
    if(fd >= 0) 
    {
        // 尝试两种常见的关闭命令
        ioctl(fd, 1, 1); // 这里的 1 代表关闭指令
        ioctl(fd, 0, 0); // 双重保险
        close(fd);       // 关闭设备文件
    }
}

// 触发SOS函数
void trigger_sos(void) 
{
    // 如果已经在运行，直接返回
    if (is_sos_running == 1) return;
    // 如果没有联系人，先加载
    if (contact_count == 0) load_contacts();
    is_sos_running = 1; // 加锁，标记正在运行

    // 1. 清空触摸缓冲区
    // 防止点击SOS按钮时的"松开"动作被误读为"点击屏幕停止"
    struct input_event dump;
    // 获取当前标志
    int flags = fcntl(touch_fd, F_GETFL, 0);
    fcntl(touch_fd, F_SETFL, flags | O_NONBLOCK); // 设置为非阻塞模式
    while (read(touch_fd, &dump, sizeof(dump)) > 0); // 循环读取直到空
    fcntl(touch_fd, F_SETFL, flags); // 恢复阻塞模式

    // 2. 界面提示
    fill_background();
    show_bmp(ZUOCE_BMP_PATH, ZUOCE_X, ZUOCE_Y, ZUOCE_WIDTH, ZUOCE_HEIGHT); 
    char buf[128];
    if (contact_count > 0) 
    {
        sprintf(buf, "正在呼叫: %s", contacts[0].title);
        Display_bold_characterX(300, 200, buf, 0xFFFF0000, 2);
        Display_bold_characterX(300, 250, "点击屏幕任意处停止", 0xFFFFFFFF, 2); 
    } else {
        Display_bold_characterX(300, 200, "无联系人! 点击停止", 0xFFFF0000, 2);
    }
    // 给用户 0.5秒 时间抬起手指
    usleep(500000); 

    // 3. 执行3次呼叫循环
    for(int i = 0; i < 3; i++) 
    {
        if(is_sos_running == 0) break; // 检查停止标志

        printf("SOS Sequence %d/3...\n", i+1);
        
        // 蜂鸣器响 1 秒 (buzzer_beep 函数内部已包含触摸检测)
        buzzer_beep(1); 
        
        // 如果被中断，直接退出
        if(is_sos_running == 0) break;

        // 停顿 1 秒 (分段等待以支持打断)
        if (i < 2) 
        { 
            for(int k=0; k<10; k++) // 10 * 100ms = 1s
            { 
                // 每次检测触摸
                if(is_sos_running == 0 || check_touch_input()) {
                    stop_sos(); // 检测到触摸，停止
                    goto END_SOS; // 跳出所有循环
                }
                usleep(100000); // 等待100ms
            }
        }
    }
//C语言中的跳转标记
END_SOS:
    // 4. 恢复主界面
    is_sos_running = 0; // 解锁
    
    // 再次清空缓冲区，防止停止报警时的点击误触主界面
    fcntl(touch_fd, F_SETFL, flags | O_NONBLOCK);
    while (read(touch_fd, &dump, sizeof(dump)) > 0);
    fcntl(touch_fd, F_SETFL, flags);

    // 返回主界面
    show_main_func_ui();
}

// 读取联系人文件 phone.txt
void load_contacts(void) 
{
    // 读取文件
    FILE *fp = fopen("phone.txt", "r");
    if (fp == NULL) 
    {
        perror("open phone.txt failed");
        return;
    }
    // 重置联系人计数器为0
    contact_count = 0;
    // 缓冲区，用于存储读取的每行内容
    char line[64];
    // 循环读取文件，直到文件结束或达到最大联系人数量(10)
    while (fgets(line, sizeof(line), fp) != NULL && contact_count < 10) 
    {
        // 读取称呼 (去除换行符)
        // strcspn返回第一个换行符的位置，将其设为字符串结束符
        line[strcspn(line, "\n")] = 0;
        // 第一行作为联系人称呼，复制到结构体
        strcpy(contacts[contact_count].title, line);
        
        // 读取下一行作为电话
        if (fgets(line, sizeof(line), fp) != NULL) 
        {
            line[strcspn(line, "\n")] = 0;
            // 将电话号码复制到结构体
            strcpy(contacts[contact_count].phone, line);
            contact_count++;
        }
    }
    fclose(fp);
}

// 保存联系人到 phone.txt
void save_contacts(void) 
{
    FILE *fp = fopen("phone.txt", "w");
    if (fp == NULL) 
    {
        return;
    }
    // 遍历所有联系人，按 "称呼\n号码\n" 的格式写入
    for (int i = 0; i < contact_count; i++) 
    {
        fprintf(fp, "%s\n%s\n", contacts[i].title, contacts[i].phone);
    }
    fclose(fp);
}


// 用于在点击其他按钮或触发SOS后清空计数
void reset_sos_state(void)
{
    sos_click_count = 0;
}

// SOS核心逻辑处理，输入判定逻辑
void process_sos_logic(void)
{
    struct timeval current_time;
    // 获取微秒级精度的系统时间，用于计算连击间隔。
    gettimeofday(&current_time, NULL);

    // 长按 3秒 (3000ms) 
    // last_press_duration_ms 为全局变量
    if (last_press_duration_ms >= 3000) 
    {
        // 打印调试信息：检测到长按
        printf("Long Press Detected (%ld ms), Triggering SOS!\n", last_press_duration_ms);
        // 重置连击计数器，避免逻辑冲突
        reset_sos_state(); // 触发前重置，避免逻辑冲突
        // 调用触发SOS的核心函数
        trigger_sos();
        return;
    }

    // 连击
    // 计算距离上次点击的时间差(毫秒)
    long time_diff = (current_time.tv_sec - last_sos_click_time.tv_sec) * 1000 + 
                     (current_time.tv_usec - last_sos_click_time.tv_usec) / 1000;

    // 如果两次点击间隔超过 1000ms (1秒)，则重置计数器为1（当作新的一轮点击）
    if (time_diff > 1000) 
    {
        // 重置计数器为1，当前点击算作第一下
        sos_click_count = 1;
    } else 
    {
        // 间隔在1秒内，计数器加1，属于连续点击
        sos_click_count++;
    }

    // 更新全局变量：记录这次点击的时间，用于下次判断
    last_sos_click_time = current_time;
    // 打印当前状态：点击次数和按压持续时间
    printf("SOS Click Count: %d, Duration: %ld ms\n", sos_click_count, last_press_duration_ms);
    // 如果达到3次连击
    if (sos_click_count >= 3) 
    {
        printf("Triple Click Detected, Triggering SOS!\n");
        reset_sos_state(); // 触发后重置，防止点第4次又触发
        // 调用触发SOS的核心函数
        trigger_sos();
    }
}

// 显示联系人编辑界面 (列表显示，点击某一项将其置顶)
void show_contact_edit_ui(void) 
{
    // 绘制背景图
    show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    // 标题
    Display_bold_characterX(GONGBEI_X + 200, GONGBEI_Y + 20, "联系人排序(点击置顶)", TEXT_COLOR, 2);

    if (contact_count == 0) load_contacts();
    // 遍历显示所有联系人
    for(int i=0; i<contact_count; i++) 
    {
        char buf[128];
        // 格式化字符串：序号. 称呼 电话
        sprintf(buf, "%d. %s  %s", i+1, contacts[i].title, contacts[i].phone);
        // 如果是第一位，用红色突出
        int color = (i==0) ? 0xFFFF0000 : 0xFFFFFFFF;
        Display_characterX(GONGBEI_X + 50, GONGBEI_Y + 80 + i*40, buf, color, 1);
    }
    
    Display_bold_characterX(GONGBEI_X + 450, GONGBEI_Y + 330, "[ 返回设置 ]", TEXT_COLOR, 1);
}

// 绘制地图控制UI (放大/缩小按钮)
void draw_map_ui(void)
{
    // 简单的绘制按钮背景（也可以用 show_bmp 显示好看的图片）
    // 这里用文字模拟按钮
    // 放大按钮 [+]
    Display_bold_characterX(ZOOM_IN_BTN_X + 15, ZOOM_IN_BTN_Y + 15, "[+]", 0xFFFF0000, 3);
    // 缩小按钮 [-]
    Display_bold_characterX(ZOOM_OUT_BTN_X + 15, ZOOM_OUT_BTN_Y + 15, "[-]", 0xFFFF0000, 3);
    
    // 显示当前缩放级别
    char zoom_text[32];
    sprintf(zoom_text, "Zoom: %d", map_zoom);
    Display_bold_characterX(10, 440, zoom_text, 0xFF0000FF, 2); // 蓝色文字
}

// 显示在线地图函数，显示静态图片
void show_online_map(double lng, double lat)
{
    char cmd[2048];
    // 用于存放标记参数，增加长度防止溢出
    char markers_param[512] = {0}; 

    // 1.构造Markers参数：默认总是显示中心点（A标记）
    // 高德地图API markers参数格式：markers=mid,颜色,标签:经度,纬度
    // mid: 标记大小（中等）
    // 0xFF0000: 红色（16进制颜色代码）
    // A: 标记标签字母
    // %.6f: 经纬度保留6位小数（约0.11米精度）
    sprintf(markers_param, "&markers=mid,0xFF0000,A:%.6f,%.6f", lng, lat);

    // 如果有点击产生的标记，追加到后面 (使用 %7C 代表竖线 | 分隔)
    // 增加 B 标记代表点击位置
    if (has_marker) 
    {
        char temp[256];
        sprintf(temp, "%%7Cmid,0xFF0000,B:%.6f,%.6f", mark_lng, mark_lat);
        strcat(markers_param, temp);
    }

    // 2. 构造 wget 命令
    sprintf(cmd, "wget -T 10 -O %s \"http://restapi.amap.com/v3/staticmap?location=%.6f,%.6f&zoom=%d&size=800*480&scale=2&format=jpg%s&key=%s\"", 
            MAP_JPG_PATH, lng, lat, map_zoom, markers_param, AMAP_KEY);
            
    printf("Downloading: %s\n", cmd);
    
    // 界面提示
    Display_bold_characterX(250, 200, "地图加载中...", 0xFFFF0000, 2);
    // system()函数执行shell命令，返回命令执行结果
    int ret = system(cmd);
    // 检查下载是否成功（返回值为0表示成功）
    if (ret != 0) {
        fill_background();
        Display_bold_characterX(250, 200, "网络/Key错误!", 0xFFFF0000, 2);
        return;
    }

    // 3. 转码
     // 由于LCD显示需要BMP格式（或BGR24像素格式），需要将下载的JPG转换为BMP
    // 构造ffmpeg转换命令：
    // ffmpeg -i 输入.jpg -pix_fmt bgr24 -y 输出.bmp
    // -pix_fmt bgr24: 指定像素格式为BGR24（LCD需要）
    // -y: 覆盖已存在的输出文件
    // > /dev/null 2>&1: 丢弃所有输出（静默执行）
    sprintf(cmd, "%s -i %s -pix_fmt bgr24 -y %s > /dev/null 2>&1", 
            FFMPEG_PATH, MAP_JPG_PATH, MAP_BMP_PATH);
     // 执行格式转换
    system(cmd);

    // 4. 显示
    // 检查转换后的BMP文件是否存在（access函数检查文件可访问性）
    if(access(MAP_BMP_PATH, F_OK) == 0) 
    {
        show_bmp(MAP_BMP_PATH, 0, 0, 800, 480);
        draw_map_ui(); // 绘制UI
    } 
}

void show_bmp_3(const char *bmp_path) 
{
    // 调用 show_bmp，起始坐标(0,0)，宽高(800,480)
    show_bmp(bmp_path, 0, 0, 800, 480);
}

// 在显存上画一个点 (32bpp)
void draw_pixel(int x, int y, unsigned int color) 
{
    // 边界检查，防止越界导致段错误
    if (x < 0 || x >= 800 || y < 0 || y >= 480) return; 
    
    // p 是全局的显存映射指针
    unsigned int *lcd_mem = (unsigned int *)p;
    lcd_mem[y * 800 + x] = color;
}

// Bresenham 画线算法
// 用于在两点之间绘制一条直线
// 参数：x0,y0-起点坐标，x1,y1-终点坐标，color-线条颜色
void draw_line(int x0, int y0, int x1, int y1, unsigned int color) 
{
     // dx: X轴方向总步长(绝对值) | sx: X轴方向步进符号(1向右/-1向左)
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    // dy: Y轴方向总步长(绝对值) | sy: Y轴方向步进符号(1向下/-1向上)
    int dy = abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    // err: 误差项，初始化为(dx,-dy中较大值)/2，用于决定何时沿Y轴移动
    int err = (dx > dy ? dx : -dy) / 2, e2;
    // 无限循环，直到画到终点
    for (;;) 
    {
        // 在当前坐标画点
        draw_pixel(x0, y0, color);
        // 检查是否到达终点
        if (x0 == x1 && y0 == y1) break;
        // 保存当前误差值
        e2 = err;
        // 如果误差大于-X方向步长，沿X方向移动一步
        if (e2 > -dx) { err -= dy; x0 += sx; }
        // 如果误差小于Y方向步长，沿Y方向移动一步
        if (e2 < dy) { err += dx; y0 += sy; }
    }
}


//brief 绘制倒车辅助轨迹线
// 在屏幕上绘制梯形和横线，叠加在摄像头画面上
void draw_parking_guide_lines(void) 
{
    // --- 1. 绘制两侧梯形边线 (通常用绿色表示路径边界) ---
    // 为了让线条看起来更粗，我们平行画几条线
    
    // 左侧边线 (从底部向远处收缩)
    // 底部点(180, 479) -> 顶部点(330, 150)
    // Y坐标向下增大，479接近底部，150接近顶部
    draw_line(180, 479, 330, 150, LINE_COLOR_GREEN);
    draw_line(181, 479, 331, 150, LINE_COLOR_GREEN); // 加粗
    draw_line(182, 479, 332, 150, LINE_COLOR_GREEN); // 加粗

    // 右侧边线 (对称)
    // 底部点(620, 479) -> 顶部点(470, 150)
    draw_line(620, 479, 470, 150, LINE_COLOR_GREEN);
    draw_line(619, 479, 469, 150, LINE_COLOR_GREEN); // 加粗
    draw_line(618, 479, 468, 150, LINE_COLOR_GREEN); // 加粗


    // --- 2. 绘制横向距离警示线 ---

    // [远端] 绿色安全线 (在梯形顶部附近)
    draw_line(330, 150, 470, 150, LINE_COLOR_GREEN);
    draw_line(330, 151, 470, 151, LINE_COLOR_GREEN);

    // [中间] 黄色警告线 (大约在屏幕中部偏下)
    // 需要计算梯形腰线在特定Y坐标(如Y=320)处的X坐标，这里取近似值
    draw_line(255, 320, 545, 320, LINE_COLOR_YELLOW);
    draw_line(255, 321, 545, 321, LINE_COLOR_YELLOW);
    draw_line(255, 322, 545, 322, LINE_COLOR_YELLOW);

    // [近端] 红色停止线 (最靠近车尾，屏幕底部附近)
    // Y=440 处的近似宽度
    draw_line(200, 440, 600, 440, LINE_COLOR_RED);
    draw_line(200, 441, 600, 441, LINE_COLOR_RED);
    draw_line(200, 442, 600, 442, LINE_COLOR_RED);
    draw_line(200, 443, 600, 443, LINE_COLOR_RED); // 红色线画最粗
}

// ================== YUV转RGB表初始化 ==================
// RGB：示器用的（每个像素独立颜色）
// YUV：摄像头用的（亮度和颜色分开，可压缩）
void yuv2rgb_init(void)
{
    // 静态局部变量，记录是否已经初始化过
    // 静态变量只在第一次调用时初始化为0，后续调用保持之前的值
    static int is_init = 0;
    // 如果已经初始化过，直接返回，避免重复计算
    if(is_init) return; // 避免重复初始化
    // 三层嵌套循环，计算所有可能的YUV组合对应的RGB值
    // i: Y分量(亮度)，范围0-255
    // j: U分量(色度Cb)，范围0-255
    // k: V分量(色度Cr)，范围0-255
    for(int i=0; i<256; i++) 
    {
        for(int j=0; j<256; j++) // Y分量循环
        {
            //  计算R(红色)分量
            R[i][j] = i + 1.042*(j-128); // U分量循环
            // 限幅处理：确保RGB值在0-255范围内
            // 三元运算符：如果大于255则设为255，如果小于0则设为0
            R[i][j] = R[i][j]>255 ? 255 : (R[i][j]<0 ? 0 : R[i][j]);
            // 计算B(蓝色)分量 
            B[i][j] = i + 1.772*(j-128);
            // 限幅处理
            B[i][j] = B[i][j]>255 ? 255 : (B[i][j]<0 ? 0 : B[i][j]);
            // 计算G(绿色)分量
            for(int k=0; k<256; k++) // V分量循环
            {
                G[i][j][k] = i + 0.344*(j-128)-0.714*(k-128);
                G[i][j][k] = G[i][j][k]>255 ? 255 : (G[i][j][k]<0 ? 0 : G[i][j][k]);
            }
        }
    }
    // 设置初始化标志为1，表示已经初始化完成
    is_init = 1;
}

// ================== 摄像头画面显示函数 ==================
// 将YUYV数据转换为RGB并显示在屏幕中央 (640x480 -> 800x480)
void display_camera_frame(struct camera_info *caminfo) 
{
    // 检查缓冲区是否有效
    if (!caminfo->buf[caminfo->buf_index]) return;

    // 假设摄像头分辨率 640x480
    int cam_w = caminfo->width;   // 摄像头采集宽度
    int cam_h = caminfo->height;  // 摄像头采集高度
    
    // 居中偏移量
    int x_offset = (800 - cam_w) / 2; // (800-640)/2 = 80
    if (x_offset < 0) x_offset = 0;
    // 居中偏移量：让640宽的画面在800宽的屏幕上居中显示
    // (800 - 640) / 2 = 80，左右各80像素的黑边
    // 获取当前帧的YUYV原始数据指针
    unsigned char *yuv_data = caminfo->buf[caminfo->buf_index];
    // 将全局显存指针p转换为unsigned int*类型（每个像素4字节）
    unsigned int *lcd_mem = (unsigned int *)p; // p是你的全局显存指针
    // 定义变量存储YUV分量和RGB计算结果
    // YUV分量：y0-第一个像素亮度，u-色度U，y1-第二个像素亮度，v-色度V
    int y0, u, y1, v;
    // RGB分量
    int r, g, b;
    // 合成后的像素值（ARGB格式）
    unsigned int pixel1, pixel2;

    // 遍历每一行
    for (int y = 0; y < cam_h && y < 480; y++) 
    {
        // 遍历每一列 (每次处理2个像素，YUYV格式每4字节包含2个像素)
        for (int x = 0; x < cam_w && x < 800; x += 2) 
        {
            // 计算YUYV数据中的索引位置
            // 每个像素占2字节（YUV422），每行有cam_w个像素，但每4字节才完整包含U和V
            int index = (y * cam_w + x) * 2;
            // 提取YUYV数据中的分量
            y0 = yuv_data[index];      // 第一个像素的Y（亮度）
            u  = yuv_data[index + 1];  // 两个像素共享的U（色度Cb）
            y1 = yuv_data[index + 2];  // 第二个像素的Y（亮度）
            v  = yuv_data[index + 3];  // 两个像素共享的V（色度Cr）

            // 像素1的RGB转换
            r = R[y0][v];
            g = G[y0][u][v];
            b = B[y0][u];
            // 合成ARGB像素值：A(透明度)<<24 | R<<16 | G<<8 | B
            pixel1 = (0x00 << 24) | (r << 16) | (g << 8) | b;

             // 像素2的RGB转换（与像素1共享相同的U和V分量）
            r = R[y1][v];
            g = G[y1][u][v];
            b = B[y1][u];
            pixel2 = (0x00 << 24) | (r << 16) | (g << 8) | b;

            // 写入显存 (居中显示)
            int lcd_idx = y * 800 + x + x_offset;
            // 写入显存，一次写入两个像素
            lcd_mem[lcd_idx] = pixel1;      // 写入第一个像素
            lcd_mem[lcd_idx + 1] = pixel2;  // 写入第二个像素
        }
    }
}

// ================== 摄像头采集线程 ==================
void *camera_thread_func(void *arg) 
{
    // 1. 初始化YUV转RGB查找表
    yuv2rgb_init();

    // 2. 初始化摄像头结构体
    struct camera_info cam;
    // 清零初始化
    memset(&cam, 0, sizeof(cam));

    // 3. 打开摄像头
    cam.fd = open("/dev/video7", O_RDWR);
    // 如果打开失败
    if(cam.fd < 0) 
    {
        printf("打开摄像头失败，尝试 video0...\n");
        cam.fd = open("/dev/video0", O_RDWR);// 尝试video0设备
        if(cam.fd < 0) return NULL;
    }

    // 4. 设置摄像头采集格式
    struct v4l2_format fmt;// V4L2格式结构体
    memset(&fmt, 0, sizeof(fmt));
     // 设置格式类型为视频采集
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    // 设置分辨率为640x480
    fmt.fmt.pix.width = 640;
    fmt.fmt.pix.height = 480;
    // 设置像素格式为YUYV（YUV422打包格式）
    // 每个像素16位：Y0 U Y1 V，两个像素共用U和V分量
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV; 
    // 调用ioctl设置格式
    if (ioctl(cam.fd, VIDIOC_S_FMT, &fmt) < 0) 
    {
        perror("设置格式失败");
        close(cam.fd);
        return NULL;
    }
    // 保存实际设置的宽高到结构体
    cam.width = fmt.fmt.pix.width;
    cam.height = fmt.fmt.pix.height;

    // 5. 申请缓冲区
    struct v4l2_requestbuffers req;// 缓冲区请求结构体
    memset(&req, 0, sizeof(req));
     // 申请4个缓冲区（双缓冲/三缓冲常用）
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 缓冲区类型为视频采集
    req.memory = V4L2_MEMORY_MMAP; // 内存映射方式（内核空间→用户空间）
    ioctl(cam.fd, VIDIOC_REQBUFS, &req);// 申请缓冲区
    // 保存实际分配的缓冲区数量
    cam.buf_num = req.count;
    // 为缓冲区指针数组分配内存
    cam.buf = calloc(cam.buf_num, sizeof(unsigned char*));
    // 为缓冲区大小数组分配内存
    cam.buf_size = calloc(cam.buf_num, sizeof(int));

    // 6. 内存映射：将内核缓冲区映射到用户空间
    struct v4l2_buffer v4lbuf; // 缓冲区信息结构体
    for (int i = 0; i < cam.buf_num; i++) 
    {
        memset(&v4lbuf, 0, sizeof(v4lbuf));
        v4lbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;  // 缓冲区类型
        v4lbuf.memory = V4L2_MEMORY_MMAP;           // 内存映射方式
        v4lbuf.index = i;                           // 缓冲区索引
        // 查询缓冲区信息（获取长度和偏移量）
        ioctl(cam.fd, VIDIOC_QUERYBUF, &v4lbuf);
        // 保存缓冲区大小
        cam.buf_size[i] = v4lbuf.length;
        // 内存映射：将内核缓冲区映射到用户空间
        // mmap参数：
        // NULL - 让系统自动选择映射地址
        // v4lbuf.length - 映射长度
        // PROT_READ | PROT_WRITE - 可读可写权限
        // MAP_SHARED - 共享映射
        // cam.fd - 文件描述符
        // v4lbuf.m.offset - 缓冲区在内核中的偏移量
        cam.buf[i] = mmap(NULL, v4lbuf.length, PROT_READ | PROT_WRITE, 
                          MAP_SHARED, cam.fd, v4lbuf.m.offset);
        
        // 将缓冲区放入驱动队列（入队），等待填充数据
        ioctl(cam.fd, VIDIOC_QBUF, &v4lbuf);
    }

    // 7. 开启视频流
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 流类型
    ioctl(cam.fd, VIDIOC_STREAMON, &type);  // 启动视频流

    printf("摄像头线程启动，开始采集...\n");

    // 8. 循环采集显示
    while (camera_thread_running) 
    {
        memset(&v4lbuf, 0, sizeof(v4lbuf));  // 清零缓冲区结构体
        v4lbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;   // 设置类型
        v4lbuf.memory = V4L2_MEMORY_MMAP;            // 设置内存方式

         // 从驱动队列取出一个已填充数据的缓冲区（出队）
        // VIDIOC_DQBUF：取出已采集好数据的缓冲区
        if (ioctl(cam.fd, VIDIOC_DQBUF, &v4lbuf) == 0) 
        {
            // 保存当前缓冲区索引
            cam.buf_index = v4lbuf.index;
            
            // 将摄像头画面刷到显存上
            display_camera_frame(&cam);
            //在画面之上叠加绘制倒车轨迹线
            draw_parking_guide_lines();
            // 入队 (还给驱动)
            ioctl(cam.fd, VIDIOC_QBUF, &v4lbuf);
        }
    }

    // 9. 清理资源
    // 停止视频流采集
    ioctl(cam.fd, VIDIOC_STREAMOFF, &type);
    // 解除内存映射
    for (int i = 0; i < cam.buf_num; i++) 
    {
        munmap(cam.buf[i], cam.buf_size[i]);  // 释放映射的内存
    }
   // 释放动态分配的内存
    free(cam.buf);        // 释放缓冲区指针数组
    free(cam.buf_size);   // 释放缓冲区大小数组
    
    // 关闭摄像头设备文件
    close(cam.fd);
    
    printf("摄像头线程退出。\n");
    return NULL;  // 线程函数返回
}


// 处理设置界面的点击
int handle_settings_touch(int x, int y) 
{
    // settings_sub_mode：设置子模式状态变量
    // 0-主设置菜单，1-修改密码，2-修改联系人
    if (settings_sub_mode == 0) 
    { 
        // 点击修改密码
        if (x >= SETTING_BTN_PWD_X && x <= SETTING_BTN_PWD_X + 300 &&
            y >= SETTING_BTN_PWD_Y && y <= SETTING_BTN_PWD_Y + 60) 
            {
            // 切换子模式状态
            settings_sub_mode = 1;
            
            // 1. 清屏，准备显示密码输入界面
            fill_background(); // 清屏
            // 2. 显示提示文字
            Display_bold_characterX(250, 100, "请输入6位新密码", TEXT_COLOR, 2);
            // 3. 显示数字键盘界面（0-9和删除键）
            show_pwd_input_ui();
            // 4. 等待用户触摸输入密码
            // input_pwd_by_touch()：阻塞函数，等待用户输入6位密码
            char *pwd1 = input_pwd_by_touch();
            // 5. 验证密码长度是否为6位
            if(strlen(pwd1) != 6) 
            {
                Display_bold_characterX(250, 350, "错误: 必须为6位!", 0xFFFF0000, 2);
                sleep(2);//显示两秒提示
            } 
            else 
            {
                // 长度正确，进入确认流程
                // 6. 清屏，显示确认提示
                fill_background();
                Display_bold_characterX(250, 100, "请再次输入确认", TEXT_COLOR, 2);
                // 7. 再次显示数字键盘，等待确认输入
                show_pwd_input_ui();
                // 8. 获取第二次输入
                char *pwd2 = input_pwd_by_touch();
                // 9. 比较两次输入是否一致
                if (strcmp(pwd1, pwd2) == 0) 
                {
                    // 两次输入一致，保存新密码
                    gai_password(pwd1);// 调用修改密码的底层函数写入文件
                    Display_bold_characterX(150, 400, "修改成功!", TEXT_COLOR, 2);
                } else {
                    // 两次输入不一致，显示错误
                    Display_bold_characterX(250, 20, "两次输入不一致!", 0xFFFF0000, 2);
                }
                // 释放第二次输入的内存
                free(pwd2);
            }
            // 释放第一次输入的内存
            free(pwd1);
            // 等待一秒
            sleep(1);
            // 恢复主设置模式
            settings_sub_mode = 0;
            show_main_func_ui(); // 返回主界面
            return 1;
        }
        
        // 点击修改联系人
        else if (x >= SETTING_BTN_SOS_X && x <= SETTING_BTN_SOS_X + 400 &&
                 y >= SETTING_BTN_SOS_Y && y <= SETTING_BTN_SOS_Y + 60) {
            // 切换子模式到联系人编辑模式
            settings_sub_mode = 2;
            // 显示联系人编辑界面
            show_contact_edit_ui();
            return 1;// 事件已处理
        }
    } 
    // ================== 联系人编辑模式处理 ==================
    else if (settings_sub_mode == 2) { // 联系人编辑模式
        // 点击列表项进行交换 (置顶)
        for (int i=0; i<contact_count; i++) {
            // 计算第i个联系人的显示区域Y坐标
            // GONGBEI_Y: 界面背景图左上角Y坐标
            // +80: 标题区域高度
            // i*40: 每个联系人项占40像素高度
            int item_y = GONGBEI_Y + 80 + i*40;
            // 检查点击是否在第i个联系人区域内
            // item_y + 35: 每个联系人项高度为35像素
            // x > GONGBEI_X: X坐标在背景图范围内
            if (y >= item_y && y <= item_y + 35 && x > GONGBEI_X) {
                // 将点击的第i项移到第0项
                if (i > 0) {
                    // 将点击的第i项移到第0项（置顶）
                    // 如果已经是第0项(i=0)，不需要移动
                    Contact temp = contacts[i];
                    // 简单的冒泡移动，或者直接交换
                    // 这里采用将i移动到0，其他后移
                    for(int k=i; k>0; k--) 
                    {
                        contacts[k] = contacts[k-1];
                    }
                    contacts[0] = temp;
                    save_contacts(); // 保存到文件
                    // 刷新联系人编辑界面，显示新的排序
                    show_contact_edit_ui(); 
                }
                // 事件已处理
                return 1;
            }
        }
        
        // 点击返回
        // 判断坐标是否在返回按钮区域内
        // GONGBEI_X+450: 返回按钮X坐标
        // GONGBEI_Y+330: 返回按钮Y坐标
        if (x >= GONGBEI_X + 450 && y >= GONGBEI_Y + 330) {
            // 返回主设置菜单模式
            settings_sub_mode = 0;
            // 显示主功能界面
            show_main_func_ui();
            // 事件已处理
            return 1;
        }
    }
    return 0;
}

// 绘制单个16x16汉字 (color: 颜色)
// 参数：x,y - 汉字左上角在屏幕上的坐标
//       char_idx - 汉字在字库中的索引号
//       color - 汉字颜色（32位ARGB格式）
void Draw_Chinese_16x16(int x, int y, int char_idx, unsigned int color) 
{
    // 将范围扩大到 10，否则"大中小"无法显示
    if(char_idx < 0 || char_idx > 10) return; 
     // 获取对应汉字的点阵数据指针
    // weather_font_16x16 是一个三维数组：字库[字符索引][32字节数据]
    // 每个汉字用32字节（16行×2字节/行）的点阵数据表示
    const unsigned char *p_matrix = weather_font_16x16[char_idx];
    
    // 遍历16x16点阵
    // i: 行索引（0-15），共16行
    for(int i = 0; i < 16; i++) 
    {   
        // k: 字节索引（0或1），每行16个点，用2个字节表示（16÷8=2）
        for(int k = 0; k < 2; k++) 
        {    
            // 获取当前字节：第i行的第k个字节
            // 计算偏移量：i*2 + k
            // 例如：第3行(i=2)：p_matrix[2*2+0]=字节0，p_matrix[2*2+1]=字节1
            unsigned char byte = p_matrix[i*2 + k];
            // 遍历字节的8个位（像素）
            // j: 位索引（0-7），每个位代表一个像素点的亮/灭
            for(int j = 0; j < 8; j++) 
            { 
                // 检查当前位是否为1（是否需要绘制像素）
                // 位运算：byte & (0x80 >> j)
                // 0x80 = 1000 0000（二进制）
                // >> j: 向右移动j位，依次检查每个位
                // 例：j=0时检查最高位，j=7时检查最低位
                if(byte & (0x80 >> j)) 
                {
                    // 如果该位为1，在对应位置绘制像素
                    // x + k*8 + j: 计算像素的X坐标
                    // k=0时：使用字节0的8位（第0-7列）
                    // k=1时：使用字节1的8位（第8-15列）
                    // y + i: 计算像素的Y坐标（当前行）
                    draw_pixel(x + k*8 + j, y + i, color);
                }
            }
        }
    }
}

// 根据 API 的 UTF-8 数据，查找对应的 GB2312 显示字符串
// 返回值: 指向 WeatherMap 结构体的指针，如果没找到返回 NULL
WeatherMap* get_weather_mapping(char *api_text) 
{
    if (!api_text) return NULL;

    // 遍历映射表
    for (int i = 0; weather_map[i].utf8_code != NULL; i++) {
        // 使用 strstr 进行模糊匹配
        // 只要 api_text 里包含了特征码 (比如包含了"晴"的UTF8码)，就认为匹配成功
        if (strstr(api_text, weather_map[i].utf8_code)) {
            return &weather_map[i];
        }
    }
    return NULL;
}

// ================== 天气显示函数 ==================
void Display_Weather_Text_Fixed(int x, int y, char *text, unsigned int default_color) 
{
    // 安全检查：如果传入的text指针为NULL，直接返回
    if(!text) return;

    printf("[Weather Map] Raw Input: %s\n", text); // 调试打印

    // 1. 查表：把 UTF-8 转成 GB2312 映射项
    WeatherMap *map_item = get_weather_mapping(text);

    if (map_item != NULL) 
    {
        // 2. 显示映射表里的汉字
        printf("[Weather Map] Found: %s\n", map_item->gbk_display);
        
        // 使用 map_item->gbk_display，这已经是 GB2312 编码的了
        // 使用 map_item->color_code，这样不同天气颜色还不一样
        Display_bold_characterX(x, y, (char*)map_item->gbk_display, map_item->color_code, 2);
    } 
    else {
        // 3. 没找到匹配的 (比如API返回了"霾")
        printf("[Weather Map] Not Found!\n");
        // 显示一个默认值，避免乱码
        Display_bold_characterX(x, y, "未知", default_color, 2);
    }
}

// 1. 下载天气数据 
void update_weather_data(void) 
{
    char cmd[512];
    
    // 获取实时天气
    // 构造wget命令，下载当前时刻的天气信息
    // API格式说明：
    // http://api.seniverse.com/v3/weather/now.json?key=API密钥&location=纬度:经度&language=zh-Hans&unit=c
    // 参数详解：
    // -T 5: wget超时时间5秒，防止网络不好时无限等待
    // -O /tmp/weather_now.json: 输出到指定文件
    // key=%s: 心知天气API密钥
    // location=%.2f:%.2f: 位置参数，格式"纬度:经度"（心知天气的特殊格式）
    // language=zh-Hans: 返回中文简体
    // unit=c: 温度单位为摄氏度
    sprintf(cmd, "wget -T 5 -O %s \"%s?key=%s&location=%.2f:%.2f&language=zh-Hans&unit=c\"", 
            WEATHER_JSON_NOW, API_NOW_URL, SENIVERSE_KEY, curr_lat, curr_lng);
    // 打印调试信息，显示实际执行的命令
    printf("Downloading Now: %s\n", cmd);
    // 执行命令下载实时天气数据
    system(cmd);

    // ---------- 下载天气预报数据 ----------
    // 构造wget命令，下载未来几天的天气预报
    // API格式说明：
    // http://api.seniverse.com/v3/weather/daily.json?key=API密钥&location=纬度:经度&language=zh-Hans&unit=c&start=0&days=5
    // 额外参数：
    // start=0: 从今天开始
    // days=5: 获取5天预报（免费版通常只有3天）
    sprintf(cmd, "wget -T 5 -O %s \"%s?key=%s&location=%.2f:%.2f&language=zh-Hans&unit=c&start=0&days=5\"", 
            WEATHER_JSON_DAILY, API_DAILY_URL, SENIVERSE_KEY, curr_lat, curr_lng);
    printf("Downloading Daily: %s\n", cmd);
    // 执行命令下载天气预报数据
    system(cmd);
}

// 2. 解析 JSON 数据 (适配心知天气格式)
void parse_weather_data(void) 
{
    FILE *fp;               // 文件指针
    long len;               // 文件长度
    char *data;             // 文件内容缓冲区
    // cJSON解析相关指针
    cJSON *root, *results, *item0, *now, *daily, *d_item;

    // --- 解析实时天气 ---
    // 结构: {"results": [{"now": {"text": "晴", "temperature": "25"}, "location": {"name": "北京"}}]}
    // 1. 打开实时天气JSON文件（二进制只读模式）
    fp = fopen(WEATHER_JSON_NOW, "rb");
    // 文件打开成功
    if(fp) {
        // 获取文件长度：移动到文件尾 → 获取位置 → 回到文件头
        fseek(fp, 0, SEEK_END); 
        len = ftell(fp); 
        fseek(fp, 0, SEEK_SET);
        // 2. 分配内存缓冲区，大小为文件长度+1（+1用于存放字符串结束符'\0'）
        data = (char*)malloc(len + 1);
        if(data) { // 内存分配成功
            // 3. 读取整个文件到内存
            if(fread(data, 1, len, fp) > 0) {
                // 4. 确保字符串以'\0'结尾
                data[len] = 0;
                // 5. 使用cJSON库解析JSON字符串
                root = cJSON_Parse(data);
                if(root) {// JSON解析成功
                    // 6. 获取"results"对象（第一层）
                    results = cJSON_GetObjectItem(root, "results");
                    if(results) {// results存在
                        // 7. 获取results数组的第一个元素（心知天气只有1个元素）
                        item0 = cJSON_GetArrayItem(results, 0);
                        if(item0) { // 第一个元素存在
                            // 8. 获取城市名称
                            cJSON *loc = cJSON_GetObjectItem(item0, "location");
                            if(loc) {
                                
                                cJSON *name = cJSON_GetObjectItem(loc, "name");
                                if(name) 
                                // 将城市名复制到全局缓存，最多63字符（防止溢出）
                                strncpy(weather_cache.city_name, name->valuestring, 63);
                            }
                            // 9. 获取实时天气信息
                            now = cJSON_GetObjectItem(item0, "now");
                            if(now) {
                                // 获取天气描述（如"晴"）
                                cJSON *text = cJSON_GetObjectItem(now, "text");
                                // 获取温度（字符串格式）
                                cJSON *temp = cJSON_GetObjectItem(now, "temperature");
                                // 复制天气描述到缓存，最多31字符
                                if(text) strncpy(weather_cache.now_text, text->valuestring, 31);
                                 // 复制温度到缓存，最多7字符（如"25.5"）
                                if(temp) strncpy(weather_cache.now_temp, temp->valuestring, 7);
                            }
                        }
                    }
                    // 10. 释放cJSON解析树内存
                    cJSON_Delete(root);
                }
            }
             // 11. 释放文件内容缓冲区
            free(data);
        }
        // 12. 关闭文件
        fclose(fp);
    }

    // --- 解析每日预报 ---
    // 结构: {"results": [{"daily": [{"date": "...", "text_day": "...", "high": "...", "low": "..."}]}]}
    fp = fopen(WEATHER_JSON_DAILY, "rb");
    if(fp) {
        fseek(fp, 0, SEEK_END); 
        len = ftell(fp); 
        fseek(fp, 0, SEEK_SET);
        // 分配内存缓冲区
        data = (char*)malloc(len + 1);
        if(data) {
            if(fread(data, 1, len, fp) > 0) {
                data[len] = 0;
                root = cJSON_Parse(data);
                if(root) {
                    results = cJSON_GetObjectItem(root, "results");
                    if(results) {
                        // 获取results数组的第一个元素
                        item0 = cJSON_GetArrayItem(results, 0);
                        if(item0) {
                            // 获取"daily"数组（天气预报数组）
                            daily = cJSON_GetObjectItem(item0, "daily");
                            if(daily) {
                                // 获取数组长度，限制最大15（防止数组溢出）
                                int count = cJSON_GetArraySize(daily);
                                weather_cache.daily_count = (count > 15) ? 15 : count;
                                 // 遍历每一天的预报数据
                                for(int i=0; i<weather_cache.daily_count; i++) {
                                    // 获取数组中的第i个元素
                                    d_item = cJSON_GetArrayItem(daily, i);
                                    // 提取各字段
                                    cJSON *date = cJSON_GetObjectItem(d_item, "date");
                                    // 白天天气
                                    cJSON *text = cJSON_GetObjectItem(d_item, "text_day");
                                    // 最高温度
                                    cJSON *high = cJSON_GetObjectItem(d_item, "high");
                                    // 最低温度
                                    cJSON *low = cJSON_GetObjectItem(d_item, "low");
                                    // 复制日期（格式：YYYY-MM-DD），最多15字符
                                    if(date) strncpy(weather_cache.daily[i].date, date->valuestring, 15);
                                     // 复制白天天气描述，最多31字符
                                    if(text) strncpy(weather_cache.daily[i].text_day, text->valuestring, 31);
                                    // 心知返回的是字符串数字，使用atoi将字符串转为整数
                                    if(high) weather_cache.daily[i].temp_high = atoi(high->valuestring);
                                    if(low)  weather_cache.daily[i].temp_low  = atoi(low->valuestring);
                                }
                            }
                        }
                    }
                    // 24. 释放cJSON解析树内存
                    cJSON_Delete(root);
                }
            }
            free(data);
        }
        fclose(fp);
    }
}

// 显示天气主界面
void draw_weather_home(void) 
{
    // 1. 绘制右侧背景
    show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);

    // 2.显示城市名
    Display_bold_characterX(GONGBEI_X + 20, GONGBEI_Y + 20, "郫都区 胜利北街", TEXT_COLOR, 2);
   
    // 3. 显示温度 (左侧大字，白色)
    char buf[32];
    sprintf(buf, "%s℃", weather_cache.now_temp);
    Display_bold_characterX(GONGBEI_X + 60, GONGBEI_Y + 120, buf, 0xFFFFFFFF, 5);

   // 4.在当前温度下面添加最高/最低温度
    // 判断是否有预报数据 (daily_count > 0)
    if (weather_cache.daily_count > 0) {
        char hl_buf[64];
        // 格式：高 28℃  低 20℃
        // 心知天气 daily[0] 就是当天的预报
        sprintf(hl_buf, "高:%d℃ 低:%d℃", 
                weather_cache.daily[0].temp_high, 
                weather_cache.daily[0].temp_low);
        
        // 坐标：Y=120(大字Y) + 80(大字高) + 10(间距) = 210
        // 字体：size=2 (比大字小)，颜色：0xFFFFFFFF (白色)
        Display_bold_characterX(GONGBEI_X + 60, GONGBEI_Y + 210, hl_buf, 0xFFFFFFFF, 2);
    }

    // 5. 显示天气图标和文字 (右侧区域)
    WeatherMap *map_item = get_weather_mapping(weather_cache.now_text);
    
    // 图标坐标
    int icon_x = GONGBEI_X + 380; 
    int icon_y = GONGBEI_Y + 100;

    if (map_item != NULL) {
        // A. 上方显示图片
        if (map_item->icon_path != NULL) {
            if(access(map_item->icon_path, F_OK) == 0) {
                show_bmp(map_item->icon_path, icon_x, icon_y, 80, 80);
            }
        }

        // B. 下方显示文字 (白色)
        int text_len = strlen(map_item->gbk_display); 
        int text_w = (text_len / 2) * 16 * 2; 
        int text_offset = (80 - text_w) / 2;
        if(text_offset < 0) text_offset = 0;

        int text_y = icon_y + 80 + 10;
        
        Display_bold_characterX(icon_x + text_offset, text_y, (char*)map_item->gbk_display, 0xFFFFFFFF, 2);
    } 
    else {
        Display_bold_characterX(icon_x, icon_y + 40, "未知", 0xFFFFFFFF, 2);
    }

    // 6. 底部提示
    Display_bold_characterX(GONGBEI_X + 180, GONGBEI_Y + 320, "[ 点击查看多天走势 ]", 0xFFFFFFFF, 2);
}

//  绘制折线图
void draw_weather_chart(void) 
{
    // 1. 清空背景
    show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    // 显示标题
    Display_bold_characterX(GONGBEI_X + 20, GONGBEI_Y + 15, "未来天气走势", TEXT_COLOR, 1);

    // ================== 布局参数调整 ==================
    // 整个区域高度约 380 (GONGBEI_HEIGHT)
    // 顶部留给日期和图标，底部留给折线图
    
    int start_x = GONGBEI_X + 60;  // 第一列的起始X
    int item_w = 140;              // 列宽

    // 折线图的基准线（温度坐标换算基准）
    // 设计思路：将温度值映射到屏幕Y坐标
    // 假设最高温35度：基准Y - 35*4 = 实际Y（位于中部）
    // 假设最低温0度：基准Y - 0 = 基准Y（位于底部）
    // 系数3或4是为了控制温度变化在屏幕上的显示幅度
    int base_y_max = GONGBEI_Y + 300; 
    int base_y_min = GONGBEI_Y + 350; 
     // 存储折线图坐标的数组
    // p_max[][0]=X坐标，p_max[][1]=最高温Y坐标
    // p_min[][0]=X坐标，p_min[][1]=最低温Y坐标
    // 最多6天数据（但心知天气免费版通常只有3天）
    int p_max[6][2], p_min[6][2]; // 存储折线图坐标
    // 实际绘制的天数
    int count = 0;

    // ================== 循环绘制每一天 ==================
    // 心知天气免费版通常只有3天数据
    for(int i=0; i<3; i++) 
    { 
        // 计算实际数据索引：起始页索引 + 当前循环索引
        int idx = weather_page_start + i;
        // 如果索引超出实际数据范围，跳出循环
        if(idx >= weather_cache.daily_count) break;

        // 当前列的中心线 X 坐标
        // 第0天：start_x + 0*item_w
        // 第1天：start_x + 1*item_w
        // 第2天：start_x + 2*item_w
        int cx = start_x + i * item_w;
        // 1. 显示日期 (最顶部)
        if(strlen(weather_cache.daily[idx].date) > 5)
        {
            // 只显示 MM-DD，跳过年份
            // weather_cache.daily[idx].date格式：YYYY-MM-DD
            // +5 跳过前5个字符"YYYY-"，显示"MM-DD"
            Display_bold_characterX(cx - 25, GONGBEI_Y + 45, weather_cache.daily[idx].date + 5, TEXT_COLOR, 1);
        }

        // 2. 显示天气图标 (80x80)
        // 查找映射表
        WeatherMap *map_item = get_weather_mapping(weather_cache.daily[idx].text_day);
        
        // 图标显示在日期下方
        // icon_y: 图标顶部Y坐标 = 界面顶部 + 70像素（日期下方）
        int icon_y = GONGBEI_Y + 70;
        // icon_x: 图标左侧X坐标 = 列中心 - 40像素（80宽图标居中）
        int icon_x = cx - 40; // 居中 (cx是中心，图标宽80，所以减40)
        // 检查映射是否成功且图标文件存在
        if (map_item != NULL && map_item->icon_path != NULL) {
             // access函数检查文件是否存在（F_OK标志）
            if(access(map_item->icon_path, F_OK) == 0) {
                // 显示80x80天气图标
                show_bmp(map_item->icon_path, icon_x, icon_y, 80, 80);
            }
        }

        // 3. 显示天气文字 (图标下方)
        // 居中计算：假设文字宽32(2个字)，偏移 (80-32)/2 = 24
        // icon_x 是图标左边缘，文字基于图标左边缘偏移
        if (map_item != NULL) {
            // 获取GB2312显示文本的长度（字节数）
            int text_len = strlen(map_item->gbk_display);
            // 计算文字显示宽度：每个中文字符16像素×字号2
            // text_len/2：中文字符数（每个中文字占2字节）
            // 16 * 2：每个字符宽16像素，字号2倍放大
            int text_w = (text_len / 2) * 16 * 2; // 字号2
            // 计算居中偏移：(图标宽度 - 文字宽度) / 2
            int text_offset = (80 - text_w) / 2;
            // 显示天气文字
            Display_bold_characterX(icon_x + text_offset+10, icon_y + 85, (char*)map_item->gbk_display, 0xFFFFFFFF, 1);
        }

        // 4. 计算折线图坐标 (图标再下方)
        // 将温度值转换为屏幕Y坐标
        // 公式：基准线Y - 温度×缩放系数
        // 系数3：每1度温度对应3像素垂直变化
        // 温度越高，Y坐标越小（屏幕向上）
        int y_h = base_y_max - (weather_cache.daily[idx].temp_high * 3); // 系数改小一点(3)防止画出屏幕
        int y_l = base_y_min - (weather_cache.daily[idx].temp_low * 3);

        // 记录坐标用于连线
        p_max[i][0] = cx; p_max[i][1] = y_h;  // 最高温点坐标
        p_min[i][0] = cx; p_min[i][1] = y_l;  // 最低温点坐标

        // 画点，用圆形标记
        draw_circle(cx, y_h, 4, 0); // 高温点
        draw_circle(cx, y_l, 4, 0); // 低温点
        
        // 画数值 (高温在点上方，低温在点下方)
        char tbuf[8]; // 温度文本缓冲区
        // 高温数值：显示在点上方20像素处
        sprintf(tbuf, "%d", weather_cache.daily[idx].temp_high);
        Display_characterX(cx - 10, y_h - 20, tbuf, 0xFFFFFFFF, 1); 
         // 低温数值：显示在点下方10像素处
        sprintf(tbuf, "%d", weather_cache.daily[idx].temp_low);
        Display_characterX(cx - 10, y_l + 10, tbuf, 0xFFFFFFFF, 1); 
         // 成功绘制一天，计数器加1
        count++;
    }

    // ================== 绘制折线 ==================
    // 连接各天的温度点形成折线
    for(int i=0; i<count-1; i++) {
        // 绘制最高温折线（红色）
        // 主线条
        draw_line(p_max[i][0], p_max[i][1], p_max[i+1][0], p_max[i+1][1], 0xFFFF0000); // 红线
        // 偏移1像素再画一次，实现加粗效果
        draw_line(p_max[i][0], p_max[i][1]+1, p_max[i+1][0], p_max[i+1][1]+1, 0xFFFF0000);
        // 绘制最低温折线（绿色）
        // 主线条
        draw_line(p_min[i][0], p_min[i][1], p_min[i+1][0], p_min[i+1][1], 0xFF00FF00); // 绿线
        // 偏移1像素加粗
        draw_line(p_min[i][0], p_min[i][1]+1, p_min[i+1][0], p_min[i+1][1]+1, 0xFF00FF00);
    }

    // 返回按钮
    Display_bold_characterX(GONGBEI_X + 450, GONGBEI_Y + 340, "[ 返回 ]", TEXT_COLOR, 1);
}

// 天气专用触摸处理
int handle_weather_touch(int x, int y, int slide) 
{
    // weather_view_mode: 天气视图模式标志
    // 0 = 天气主页（显示当前天气简报）
    // 1 = 天气图表页（显示温度趋势图）
    if (weather_view_mode == 0) 
    {
         // 主页逻辑：点击任意处进入图表页
        // 条件：slide == -1 表示是点击事件（不是滑动）
        //        x > GONGBEI_X 确保点击在天气显示区域内（排除左侧图标区）
        if (slide == -1 && x > GONGBEI_X) 
        {
            // 切换到图表页模式
            weather_view_mode = 1;
            // 重置图表页起始索引为0（从第1天开始显示）
            weather_page_start = 0;
            // 刷新界面显示图表（show_main_func_ui会检测weather_view_mode状态）
            show_main_func_ui();
            return 1;
        }
    } 
    else 
    {
        // 图表页：处理滑动
        if (slide == LEFT) 
        {
            // 左滑 -> 下一页（显示更晚的日期）
            // 检查条件：下一页是否还有数据可显示
            // weather_page_start + 5 < weather_cache.daily_count
            // 含义：当前起始索引+5天 < 总数据天数（这里5可能是预留，实际显示3天）
            if (weather_page_start + 5 < weather_cache.daily_count) {
                // 起始索引加1，显示下一组数据
                weather_page_start++;
                show_main_func_ui();
            }
            return 1;
        }
        else if (slide == RIGHT) 
        {
            // 右滑 -> 上一页
            // 检查条件：当前不是第1页（weather_page_start > 0）
            if (weather_page_start > 0) {
                // 起始索引减1，显示上一组数据
                weather_page_start--;
                show_main_func_ui();
            }
            return 1;
        }
        // 点击右下角区域返回天气主页
        // 条件：x > GONGBEI_X + 400（右侧区域）且 y > GONGBEI_Y + 300（底部区域）
        if (x > GONGBEI_X + 400 && y > GONGBEI_Y + 300) {
            // 切换回天气主页模式
            weather_view_mode = 0;
            // 刷新界面显示主页
            show_main_func_ui();
            return 1;
        }
    }
    return 0;
}

// 显示设置界面
void show_settings_ui(void)
{
    // 显示gongbei背景
    show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    
    // 显示设置标题
    Display_bold_characterX(GONGBEI_X + 200, GONGBEI_Y + 20, "设置", TEXT_COLOR, 2);
    
    // 显示修改密码按钮
    Display_bold_characterX(SETTING_BTN_PWD_X, SETTING_BTN_PWD_Y, "修改密码", TEXT_COLOR, 2);
    
    // 显示修改联系人按钮
    Display_bold_characterX(SETTING_BTN_SOS_X, SETTING_BTN_SOS_Y, "修改联系人", TEXT_COLOR, 2);
}

// 显示主功能界面
void show_main_func_ui(void) 
{
    //填充全局背景
    fill_background();
    //总是显示左侧图标
    show_bmp(ZUOCE_BMP_PATH, ZUOCE_X, ZUOCE_Y, ZUOCE_WIDTH, ZUOCE_HEIGHT);
    // 总是显示设置图标
    show_bmp(SHEZHI_BMP_PATH, SHEZHI_X,SHEZHI_Y, SHEZHI_WIDTH, SHEZHI_HEIGHT);
    // 显示退出图标
    show_bmp(EXIT_BMP_PATH, EXIT_BTN_X, EXIT_BTN_Y, EXIT_BTN_W, EXIT_BTN_H);
    if (current_right_mode == 0) 
    {
        // 显示主界面布局
        // 显示右上语音图标
        show_bmp(YOUSHANG_BMP_PATH, YOUSHANG_X, YOUSHANG_Y, YOUSHANG_WIDTH, YOUSHANG_HEIGHT);
        // 显示音乐标
        show_bmp(YINBEI_BMP_PATH, YINBEI_X, YINBEI_Y, YINBEI_WIDTH, YINBEI_HEIGHT);
        // 显示天气图标
        show_bmp(TIANBEI_BMP_PATH, TIANBEI_X, TIANBEI_Y, TIANBEI_WIDTH, TIANBEI_HEIGHT);
        // 显示右下图标
        show_bmp(YOUXIA_BMP_PATH, YOUXIA_X, YOUXIA_Y, YOUXIA_WIDTH, YOUXIA_HEIGHT);
        
        // 根据播放状态显示播放/暂停按钮图片
        const char* yinbei_play_btn_path;
        if (play_status == 1) 
        {
            yinbei_play_btn_path = YINBEI_ZHANG_BMP_PATH;  // 播放中显示暂停按钮
        } else {
            yinbei_play_btn_path = YINBEI_BO_BMP_PATH;     // 暂停/未播放显示播放按钮
        }
        // 显示播放/暂停按钮图片（居中显示）
        show_bmp(yinbei_play_btn_path, YINBEI_PLAY_BTN_X, YINBEI_PLAY_BTN_Y, 
                YINBEI_PLAY_BTN_W, YINBEI_PLAY_BTN_H);
        
        // 在yinbei区域显示当前播放的歌曲名和歌手
        if (music_count > 0 && current_music_idx < music_count && play_status != 0) 
        {
            char* display_name = get_song_display_name(music_paths[current_music_idx]);
            if (display_name) 
            {
                // 分割字符串，获取歌曲名和歌手
                char* song_name = strtok(display_name, "\n");  // 第一行：歌曲名
                char* singer_name = NULL;
                
                // 获取歌手名（如果有的话）
                singer_name = strtok(NULL, "\n");
                
                if (song_name) 
                {
                    // 计算歌曲名居中显示位置
                    int text_x = YINBEI_X + (YINBEI_WIDTH - strlen(song_name) * 8 * YINBEI_SONG_NAME_SIZE) / 2;
                     Display_bold_characterX(text_x, YINBEI_SONG_NAME_Y, song_name, TEXT_COLOR, YINBEI_SONG_NAME_SIZE);
                }
                
                // 显示歌手名（如果有的话）
                if (singer_name) 
                {
                    int singer_text_x = YINBEI_X + (YINBEI_WIDTH - strlen(singer_name) * 8 * YINBEI_SONG_NAME_SIZE) / 2;
                    int singer_text_y = YINBEI_SONG_NAME_Y + 30;  // 歌曲名下方30像素
                    Display_bold_characterX(singer_text_x, singer_text_y, singer_name, TEXT_COLOR, YINBEI_SONG_NAME_SIZE);
                }
                
                free(display_name);
            }
        }
        else if (music_count > 0)
        {
            // 显示提示文字
            Display_characterX(YINBEI_X + 100, YINBEI_SONG_NAME_Y+30, "点击播放开始音乐", TEXT_COLOR, 1);
        }
        
        // 在yinbei.bmp范围内添加"音乐播放"标题文字
        int title_text_x = YINBEI_X + YINBEI_WIDTH/2 - 170; // 4个字符
        int title_text_y = YINBEI_Y + 10;
        Display_bold_characterX(title_text_x, title_text_y, "正在播放", TEXT_COLOR, TEXT_SIZE);
        
        // 在对应区域添加文字
        // 在youshang.bmp范围内添加"语音"文字（居中显示）
        int voice_text_x = YOUSHANG_X + YOUSHANG_WIDTH/2 - 70; // 2个字符，每个16像素（TEXT_SIZE=2）
        int voice_text_y = YOUSHANG_Y + YOUSHANG_HEIGHT/2 - 20;
        Display_bold_characterX(voice_text_x, voice_text_y, "语音", TEXT_COLOR, TEXT_SIZE);
        
        // 第一行：显示固定的城市名称
        int weather_text_x = TIANBEI_X + TIANBEI_WIDTH/2 - 170; // 2个字符
        int weather_text_y = TIANBEI_Y + TIANBEI_HEIGHT/2 - 70;
        Display_bold_characterX(weather_text_x, weather_text_y, "郫都区 胜利北街", TEXT_COLOR, TEXT_SIZE);
        
        // (2) 第二行：显示实时温度 + 天气现象 (例如 "25℃  晴")
        char weather_line2[64];
        char temp_str[16];
        const char *text_str = "未知"; // 默认值
        
        // 检查数据是否有效，无效显示"--"
        if (strlen(weather_cache.now_temp) > 0) strcpy(temp_str, weather_cache.now_temp);
        else strcpy(temp_str, "--");
        
        WeatherMap *map_item = get_weather_mapping(weather_cache.now_text);
        if (map_item != NULL) {
            text_str = map_item->gbk_display; // 使用映射表中的中文
        }
        
        sprintf(weather_line2, "%s℃  %s", temp_str, text_str);
        // 坐标：Y轴下移 50像素
        Display_bold_characterX(TIANBEI_X + 20, TIANBEI_Y + 70, weather_line2, 0xFFFFFFFF, 2);
        
        // (3) 第三行：显示最高/最低气温 (例如 "高:28℃ 低:20℃")
        char weather_line3[64];
        if (weather_cache.daily_count > 0) {
            sprintf(weather_line3, "高:%d℃ 低:%d℃", 
                    weather_cache.daily[0].temp_high, 
                    weather_cache.daily[0].temp_low);
        } else {
            strcpy(weather_line3, "高:--℃ 低:--℃");
        }
        // 坐标：Y轴再下移 50像素
        Display_bold_characterX(TIANBEI_X + 20, TIANBEI_Y + 120, weather_line3, 0xFFFFFFFF, 2);

        // 在youxia.bmp范围内添加"倒车影像"文字（居中显示）
        int camera_text_x = YOUXIA_X + YOUXIA_WIDTH/2 - 150; // 4个字符
        int camera_text_y = YOUXIA_Y + YOUXIA_HEIGHT/2 - 175;
        Display_bold_characterX(camera_text_x, camera_text_y, "倒车影像", TEXT_COLOR, TEXT_SIZE);
    } 
    else if(current_right_mode == 1)
    {
        // 显示其他功能的右侧大图
        show_bmp(GONGBEI_BMP_PATH, GONGBEI_X, GONGBEI_Y, GONGBEI_WIDTH, GONGBEI_HEIGHT);
    }
    else if (current_right_mode == 2) 
    {
        // 音乐功能界面
        show_music_ui();
    }else if (current_right_mode == 3) 
    {
        // 相册功能界面
        show_album_main_ui();
    }else if(current_right_mode == 4)
    {
        // 显示设置界面
        show_settings_ui();
    }

    else if(current_right_mode == 6) // 天气模式
    {
        if(weather_view_mode == 0) {
            draw_weather_home();
        } else {
            draw_weather_chart();
        }
    }
}

// 进入地图模式的封装函数
void enter_map_mode_func(void)
{
    current_right_mode = 5; // 设置为地图模式
    
    // 重置地图状态
    map_zoom = 15;
    has_marker = 0; // 进入时不显示标记
    
    printf("enter gaode map\n");
    // 下载并显示地图
    show_online_map(curr_lng, curr_lat);
}

//左侧点击功能
static int handle_left_icon_click(int x, int y)
{
    int icon_index = check_left_icon_click(x, y);
    if (icon_index != -1) 
    {
        // 切换任何左侧功能/设置时，重置视频（停止播放、重置索引、清空显示）
        video_reset();
        // 切换模式时，顺便停止SOS（如果正在响）
        if (is_sos_running) stop_sos();
        
        if (icon_index == 6) 
        {
            if (current_user_role == 2) // 如果是访客
            {
                printf("访客无权访问设置\n");
                // 在屏幕中间显示红色提示
                Display_bold_characterX(250, 200, "访客暂无权限", 0xFFFF0000, 3);
                sleep(1); 
                // 恢复显示原界面
                show_main_func_ui(); 
                return 1; // 结束本次处理，不进入设置界面
            }
            current_right_mode = 4; // 设置界面
            song_list_mode = 0;     // 退出歌曲列表模式
            printf("enter shezhi\n");
        } else if (icon_index == 0) {
            current_right_mode = 0; // 主页
            song_list_mode = 0;     // 退出歌曲列表模式
        } else if (icon_index == 1) {
            current_right_mode = 2; // 音乐界面
            song_list_mode = 0;     // 默认进入播放界面
            open_music(); // 加载音乐列表
        } else if (icon_index == 2) { // 第三个图标：相册
            current_right_mode = 3; // 相册界面
            song_list_mode = 0;     // 退出歌曲列表模式
            album_sub_mode = 0;     // 重置相册子模式
            printf("enter album\n"); 
        } else if (icon_index == 3) {
            // 处理SOS点击
            // 如果已经在响，再次点击则停止
            if (is_sos_running) {
                stop_sos();
            } else {
                process_sos_logic(); 
            }
            return 1;
        } 
        else if (icon_index == 4) {
            // 调用封装好的地图入口函数
            enter_map_mode_func();
            return 1; 
        }else if (icon_index == 5) { // 假设天气是第6个图标 (索引5)
            current_right_mode = 6; // ★ 设置新模式号 6 为天气 ★
            weather_view_mode = 0;  // 默认看主页
            
            // 1. 显示加载提示
            fill_background();
            show_bmp(ZUOCE_BMP_PATH, ZUOCE_X, ZUOCE_Y, ZUOCE_WIDTH, ZUOCE_HEIGHT);
            Display_bold_characterX(300, 200, "正在同步天气...", TEXT_COLOR, 2);
            
            // 2. 更新并解析数据 (这会阻塞几秒钟)
            update_weather_data();
            parse_weather_data();
            
            // 3. 刷新界面
            show_main_func_ui(); 
            return 1; 
        }
        else 
        {
            current_right_mode = 1; // 其他功能
            song_list_mode = 0;     // 退出歌曲列表模式
            printf("clicked %d tubiao\n", icon_index);
        }
        // 刷新界面
        show_main_func_ui();
        return 1; // 已处理
    }
    return 0; // 未处理
}

// 处理主界面yinbei区域点击
static int handle_home_yinbei_click(int x, int y)
{   
    //范围判定
    if (current_right_mode == 0 && 
        x >= YINBEI_X && x <= YINBEI_X + YINBEI_WIDTH &&
        y >= YINBEI_Y && y <= YINBEI_Y + YINBEI_HEIGHT)
    {
        // 检查是否点击了播放/暂停按钮区域
        if (x >= YINBEI_PLAY_BTN_X && x <= YINBEI_PLAY_BTN_X + YINBEI_PLAY_BTN_W &&
            y >= YINBEI_PLAY_BTN_Y && y <= YINBEI_PLAY_BTN_Y + YINBEI_PLAY_BTN_H)
        {
            if (music_count == 0) 
            {
                open_music(); // 尝试加载音乐
                if (music_count == 0) return 1;
                current_music_idx = 0; // 设置默认索引
            }
            
            if (play_status == 0)
            {
                // 未播放 → 开始播放
                if (current_music_idx < 0 || current_music_idx >= music_count) {
                    current_music_idx = 0;
                }
                play_music(current_music_idx);
            }
            else if (play_status == 1)
            {
                // 播放中 → 暂停
                pause_music();
            }
            else if (play_status == 2)
            {
                // 暂停中 → 继续播放
                resume_music();
            }
            show_main_func_ui(); // 刷新界面
            return 1;
        }
        // 点击了yinbei区域的播放/暂停按钮左侧区域 → 上一首
        else if (x >= YINBEI_X && x < YINBEI_PLAY_BTN_X)
        {
            if (music_count > 0) 
            {
                current_music_idx = (current_music_idx - 1 + music_count) % music_count;
                if (play_status != 0)  // 如果正在播放或暂停，则切换歌曲
                {
                    play_music(current_music_idx);
                } else {
                    // 即使未播放，也更新显示
                    show_main_func_ui();
                }
            }
            return 1;
        }
        // 点击了yinbei区域的播放/暂停按钮右侧区域 → 下一首
        else if (x > YINBEI_PLAY_BTN_X + YINBEI_PLAY_BTN_W && x <= YINBEI_X + YINBEI_WIDTH)
        {
            if (music_count > 0) 
            {
                current_music_idx = (current_music_idx + 1) % music_count;
                if (play_status != 0)  // 如果正在播放或暂停，则切换歌曲
                {
                    play_music(current_music_idx);
                } else {
                    // 即使未播放，也更新显示
                    show_main_func_ui();
                }
            }
            return 1;
        }
    }
    return 0; // 未处理
}

// 处理歌曲列表模式下的触摸交互
static int handle_song_list_mode(int x, int y, int slide_result)
{
    if (song_list_mode == 1) 
    {
        // 修复：修改歌曲列表区域判断，允许点击第一首歌曲
        // 检查是否点击了歌曲列表项区域（从SONG_LIST_Y开始，排除标题区域）
        if (x >= SONG_LIST_X && x <= SONG_LIST_X + SONG_ITEM_WIDTH &&
            y >= SONG_LIST_Y + 20 && y <= SONG_LIST_Y + 20 + SONGS_PER_PAGE * SONG_ITEM_HEIGHT) 
        {
            // 计算点击的是当前页的第几首歌曲
            int clicked_page_index = (y - (SONG_LIST_Y + 20)) / SONG_ITEM_HEIGHT;
            
            // 计算实际的歌曲索引
            int clicked_index = song_list_start + clicked_page_index;
            
            // 检查点击的歌曲是否有效
            if (clicked_index < music_count && clicked_index >= 0) 
            {
                // 选择这首歌曲
                current_music_idx = clicked_index;
                printf("choice:%d music: %s\n", current_music_idx + 1, music_paths[current_music_idx]);
                // 切换后自动播放
                play_music(current_music_idx);
                // 返回音乐播放界面
                song_list_mode = 0;
                show_main_func_ui();
            }
            return 1;
        }
        
        // 检查是否点击了返回区域
        if (x >= SONG_LIST_X + 400 && x <= SONG_LIST_X + 550 &&
            y >= SONG_LIST_Y + SONGS_PER_PAGE * SONG_ITEM_HEIGHT + 20) 
        {
            // 返回音乐播放界面
            song_list_mode = 0;
            show_main_func_ui();
            return 1;
        }
        
        // 在歌曲列表模式下，检测滑动来翻页
        if (slide_result == UP) 
        {
            // 向上滑动，向下翻页
            song_list_start += SONGS_PER_PAGE;
            if (song_list_start >= music_count) 
            {
                song_list_start = (music_count > SONGS_PER_PAGE) ? music_count - SONGS_PER_PAGE : 0;
                if (song_list_start < 0) song_list_start = 0;
            }
            show_song_list();
            return 1;
        } 
        else if (slide_result == DOWN) 
        {
            // 向下滑动，向上翻页
            song_list_start -= SONGS_PER_PAGE;
            if (song_list_start < 0) 
            {
                song_list_start = 0;
            }
            show_song_list();
            return 1;
        }
    }
    return 0; // 未处理
}

// 处理音乐播放界面的触摸交互
static int handle_music_play_ui(int x, int y)
{
    if (y >= MUSIC_FUNC_BAR_Y && y <= MUSIC_FUNC_BAR_Y + PLAY_BTN_H) 
    {
        // 1. 菜单按钮（显示全部歌曲）
        if (x >= MENU_BTN_X && x < PREV_BTN_X) 
        {
            printf("打开歌曲列表\n");
            song_list_mode = 1;  // 进入歌曲列表模式
            song_list_start = 0; // 重置列表起始位置
            show_main_func_ui(); // 刷新界面
            return 1;
        }
        // 2. 上一首
        else if (x >= PREV_BTN_X && x < PLAY_BTN_X) 
        {
            if (music_count > 0) 
            {
                current_music_idx = (current_music_idx - 1 + music_count) % music_count;
                 //切换后自动播放
                play_music(current_music_idx);
            }
            return 1;
        }
        // 3. 播放/暂停切换
        else if (x >= PLAY_BTN_X && x < NEXT_BTN_X) 
        {
            if (play_status == 0) 
            {
                // 未播放状态，开始播放
                if (music_count > 0) 
                {
                    play_music(current_music_idx);
                }
            } 
            else if (play_status == 1) 
            {
                // 播放中，暂停
                pause_music();
            } 
            else if (play_status == 2) 
            {
                // 暂停中，继续播放
                resume_music();
            }
            return 1;
        }
        // 4. 下一首
        else if (x >= NEXT_BTN_X && x < VOL_DOWN_BTN_X) 
        {
            if (music_count > 0) 
            {
                current_music_idx = (current_music_idx + 1) % music_count;
                 //切换后自动播放
                play_music(current_music_idx);
            }
            return 1;
        }
       // 5. 音量减
        else if (x >= VOL_DOWN_BTN_X && x < VOL_ICON_BTN_X) 
        {
            printf("Volume Down\n");
            // 同时设置 Master (主音量) 和 Speaker (扬声器)，确保有效
            system("amixer set Master 5%- > /dev/null 2>&1"); 
            system("amixer set Speaker 5%- > /dev/null 2>&1");
            
            // 如果正在播放视频，也通知 mplayer 内部降低音量
            if(video_play_status == 1) system("echo volume -5 > /tmp/mplayer_fifo");
            return 1;
        }
        // 6. 音量加
        else if (x >= VOL_UP_BTN_X && x < MUSIC_X + MUSIC_WIDTH) 
        {
            printf("Volume Up\n");
            system("amixer set Master 5%+ > /dev/null 2>&1");
            system("amixer set Speaker 5%+ > /dev/null 2>&1");
            
            if(video_play_status == 1) system("echo volume +5 > /tmp/mplayer_fifo");
            return 1;
        }
    }
    return 0; // 未处理
}

// 处理音乐界面的触摸交互
static int handle_music_mode_touch(int x, int y)
{
    // 获取滑动事件
    int slide_result = get_slide(&x, &y);
    
    // 向左滑动 → 下一首
    if (slide_result == LEFT) 
    {
        if (music_count > 0) 
        {
            current_music_idx = (current_music_idx + 1) % music_count;
            if (play_status != 0)  // 如果正在播放或暂停，则切换歌曲
            {
                play_music(current_music_idx);
            } else {
                // 即使未播放，也更新显示
                show_main_func_ui();
            }
        }
        return 1; // 处理完滑动后返回
    }
    // 向右滑动 → 上一首
    else if (slide_result == RIGHT) 
    {
        if (music_count > 0) 
        {
            current_music_idx = (current_music_idx - 1 + music_count) % music_count;
            if (play_status != 0)  // 如果正在播放或暂停，则切换歌曲
            {
                play_music(current_music_idx);
            } else {
                // 即使未播放，也更新显示
                show_main_func_ui();
            }
        }
        return 1; // 处理完滑动后返回
    }
    
    // 处理歌曲列表模式下的触摸交互
    if (handle_song_list_mode(x, y, slide_result)) {
        return 1;
    }
    
    // 处理音乐播放界面的触摸交互
    if (handle_music_play_ui(x, y)) {
        return 1;
    }
    
    return 0; // 未处理
}

// 地图模式单独的触摸处理函数
// 返回值：1-已处理(continue)，0-未处理(继续执行后续逻辑)
int handle_map_mode_touch(int x, int y, int slide)
{
    int need_update = 0;

    // --- 1. 处理缩放按钮点击 (优先处理) ---
    // 点击放大 [+]
    if (x >= ZOOM_IN_BTN_X && x <= ZOOM_IN_BTN_X + ZOOM_BTN_W &&
        y >= ZOOM_IN_BTN_Y && y <= ZOOM_IN_BTN_Y + ZOOM_BTN_H)
    {
        if (map_zoom < 17) {
            map_zoom++;
            need_update = 1;
            printf("Zoom In: %d\n", map_zoom);
        }
    }
    // 点击缩小 [-]
    else if (x >= ZOOM_OUT_BTN_X && x <= ZOOM_OUT_BTN_X + ZOOM_BTN_W &&
                y >= ZOOM_OUT_BTN_Y && y <= ZOOM_OUT_BTN_Y + ZOOM_BTN_H)
    {
        if (map_zoom > 3) {
            map_zoom--;
            need_update = 1;
            printf("Zoom Out: %d\n", map_zoom);
        }
    }
    
    // --- 2. 处理地图点击 (添加标记) ---
    else if (slide == -1) // -1 表示点击事件，非滑动
    {
        // 如果点击了中间区域（排除左侧栏和按钮区）
        // 这里的 X范围放宽，防止边缘点不到
        if (x > ZUOCE_WIDTH + 10 && x < ZOOM_IN_BTN_X) 
        {
            // === 核心算法：屏幕坐标转经纬度 (优化版) ===
            // 高德地图 scale=2 时，图片分辨率是普通 zoom 的 2倍，但显示的地理范围不变
            // zoom=15 时，标准分辨率约为 0.0000107 度/像素
            // 但因为我们用了 scale=2，并且是在 800x480 的屏幕上显示完整图片
            // 这里的像素对应关系需要调整。
            
            // 基础分辨率 (Zoom=15, Scale=1 时的经验值)
            double base_res = 0.00001072; 
            
            // 计算当前 zoom 下的分辨率
            // 分辨率随 zoom 增加而减半
            double resolution = base_res * pow(2, 15 - map_zoom);

            // 纬度校正：Mercator投影中，经度跨度随纬度变化
            // 简单的球面近似： 经度差 = 距离 / (R * cos(lat))
            // 纬度越高，同样的屏幕像素代表的经度度数越大
            double cos_factor = cos(curr_lat * 3.1415926 / 180.0);
            if (cos_factor < 0.1) cos_factor = 0.1; // 防止除零

            // 计算偏移量
            // 屏幕中心 (400, 240)
            double delta_x = x - 400;
            double delta_y = 240 - y; // Y轴反向

            // 应用校正系数 (根据 scale=2 和实际测试微调)
            // scale=2 时，图片像素密度高，1个屏幕像素代表的地理范围可能需要乘个系数
            // 之前的 2.5 可能过大，这里调整为 1.8 左右试探，或者配合 cos 校正
            
            double offset_lng = delta_x * resolution * 2.0 / cos_factor;
            double offset_lat = delta_y * resolution * 2.0;

            // 更新标记位置
            mark_lng = curr_lng + offset_lng;
            mark_lat = curr_lat + offset_lat;
            
            has_marker = 1; // 激活标记
            need_update = 1;

            printf("Map Click: (%d,%d) -> Mark: %.6f, %.6f\n", x, y, mark_lng, mark_lat);
        }
    }

    // --- 3. 处理滑动 (移动地图中心) ---
    double move_step = 0.005 * pow(2, 15 - map_zoom);

    if (slide == LEFT) {
        curr_lng += move_step;
        need_update = 1;
    }
    else if (slide == RIGHT) {
        curr_lng -= move_step;
        need_update = 1;
    }
    else if (slide == UP) {
        curr_lat -= move_step;
        need_update = 1;
    }
    else if (slide == DOWN) {
        curr_lat += move_step;
        need_update = 1;
    }
    
    // 退出地图区域判断 (点击下方中间退出)
    // 排除缩放按钮区域
    if (x > 300 && x < 500 && y > 400) {
        // 清除标记并退出
        has_marker = 0; 
        current_right_mode = 0;
        show_main_func_ui();
        return 1; // 返回1表示已处理，外层循环continue
    }

    // 如果状态改变，重新下载显示
    if (need_update) {
        show_online_map(curr_lng, curr_lat);
    }
    
    return 1; // 只要是地图模式，都视为已处理，不走后续逻辑
}

// 主功能交互处理函数
void handle_main_func_touch(void)
{
    int x, y;       // 用于存储触摸坐标
    int slide;      // 用于存储滑动方向或点击状态

    while (1) 
    {
        // 1. 获取触摸屏输入 (阻塞等待触摸)
        // 返回值: UP/DOWN/LEFT/RIGHT (滑动) 或 -1 (点击)
        slide = get_slide(&x, &y); 

        // ==========================================================
        //  全局通用按钮处理 (优先级最高)
        // ==========================================================

        // 2. 处理 [退出] 按钮逻辑 (位于设置图标左侧)
        // 点击后终止所有后台进程并退出程序
        if (x >= EXIT_BTN_X && x <= EXIT_BTN_X + EXIT_BTN_W &&
            y >= EXIT_BTN_Y && y <= EXIT_BTN_Y + EXIT_BTN_H)
        {
            printf("检测到退出点击，程序即将结束...\n");
            
            // 强制杀死后台播放器进程 (静默模式)
            system("killall -KILL mplayer > /dev/null 2>&1");
            system("killall -KILL madplay > /dev/null 2>&1");
            
            // 停止 SOS 报警 (如果正在运行)
            if(is_sos_running) stop_sos(); 

            // 重置所有播放状态
            play_status = 0;
            video_play_status = 0;
            
            return; // 跳出函数，结束 main 函数
        }

        // 3. 处理左侧侧边栏图标点击 (主页/音乐/相册/SOS/地图/设置)
        // 如果点击了左侧栏，函数内部会切换 mode 并刷新 UI，返回 1 表示已处理
        if (handle_left_icon_click(x, y)) 
        {
            continue; // 已处理，直接进入下一次循环等待
        }

        // ==========================================================
        //  分模式处理逻辑 (根据 current_right_mode)
        // ==========================================================

        // ------------------ 模式 5: 地图模式 ------------------
        if (current_right_mode == 5) 
        {
           // 处理地图的缩放、移动和标记
           if(handle_map_mode_touch(x, y, slide))
            {
                continue; 
            }
        }
        
        // ------------------ 模式 0: 主页模式 ------------------
        else if (current_right_mode == 0) 
        {
            // 检测点击右上角 (youshang.bmp 区域)
            if (x >= YOUSHANG_X && x <= YOUSHANG_X + YOUSHANG_WIDTH &&
                y >= YOUSHANG_Y && y <= YOUSHANG_Y + YOUSHANG_HEIGHT)
            {
                printf("点击了语音区域 - 功能未开发\n");
                
                // 1. 在屏幕中央显示提示文字 (红色，大号字体)
                // 坐标(250, 200)是大概屏幕中间
                Display_bold_characterX(250, 200, "暂不支持该功能", 0xFFFF0000, 3);
                
                // 2. 延时 1 秒让用户看清提示
                sleep(1); 
                
                // 3. 恢复主界面显示 (清除提示文字)
                show_main_func_ui();
                
                continue; // 跳过本次循环剩余逻辑
            }
            // (1) 处理 [音乐小组件] (Yinbei) 点击
            // 包含播放/暂停、上一首、下一首的快捷控制
            if (handle_home_yinbei_click(x, y)) {
                continue;
            }

            // (2) 处理 [倒车影像/右下角] (Youxia) 点击 -- 【新增功能】
            // 检查坐标是否在右下角图标范围内
            if (x >= YOUXIA_X && x <= YOUXIA_X + YOUXIA_WIDTH &&
                y >= YOUXIA_Y && y <= YOUXIA_Y + YOUXIA_HEIGHT)
            {
                // ===========【新增代码 3：拦截倒车影像权限】===========
                if (current_user_role == 2) // 如果是访客
                {
                    printf("访客无权使用倒车影像\n");
                    Display_bold_characterX(250, 200, "访客暂无权限", 0xFFFF0000, 3);
                    sleep(1);
                    show_main_func_ui();
                    continue; // 跳过后续逻辑
                }
                printf(">>> enter daoche <<<\n");
                
                // A. 显示加载背景 (提升用户体验)
                // 如果没有 camera.bmp，这里可以使用 show_bmp 显示一个黑底或加载图
                //show_bmp_3("camera.bmp"); 

                // B. 启动摄像头采集线程
                // 必须使用多线程，否则 while 循环会阻塞无法检测触摸退出
                camera_thread_running = 1; // 设置标志位，允许线程运行
                pthread_t cam_tid;
                if(pthread_create(&cam_tid, NULL, camera_thread_func, NULL) != 0) {
                    printf("错误: 创建摄像头线程失败\n");
                    show_main_func_ui(); // 恢复主页
                    continue;
                }

                // C. 进入倒车影像专属的阻塞循环
                // 在此循环中，主线程只负责检测“退出”信号，画面由子线程刷新
                int tx, ty;
                while(1)
                {
                    // 获取点击坐标 (阻塞)
                    get_pos(&tx, &ty);
                    
                    // D. 检测退出条件
                    // 这里设定：点击左上角(主页图标区域) 或者 设置区域 退出
                    // ZUOCE_WIDTH 通常是 100
                    if (tx < 120 && ty < 120) 
                    {
                        printf("退出倒车影像...\n");
                        break; // 跳出内部循环
                    }
                }
                // E. 清理资源并退出
                camera_thread_running = 0;   // 1. 通知子线程停止循环
                pthread_join(cam_tid, NULL); // 2. 等待子线程完全结束 (避免资源竞争)         
                // F. 恢复主界面显示
                show_main_func_ui();
                continue; // 返回主循环
            }
        }
        
        // ------------------ 模式 2: 音乐详情模式 ------------------
        else if (current_right_mode == 2) 
        {
            // 处理播放控制栏、滑动切歌、进入列表等
            if (handle_music_mode_touch(x, y)) {
                continue;
            }
        }
        // ------------------ 模式 3: 相册/视频模式 ------------------
        else if (current_right_mode == 3) 
        {
            // 处理图片浏览、视频播放、快进快退
            if (handle_album_touch(x, y)) {
                continue;
            }
        }
        // ------------------ 模式 4: 设置模式 ------------------
        else if (current_right_mode == 4)
        {
            // 处理修改密码、修改联系人
            if (handle_settings_touch(x, y)) {
                continue;
            }
        }// ------------------ 模式 6: 天气模式 ------------------
        else if (current_right_mode == 6) 
        {
           if(handle_weather_touch(x, y, slide))
            {
                continue; 
            }
        }
    }
}

// 用于发送mplayer命令
void send_mplayer_command(const char* cmd)
{
    // 忽略管道破裂信号，防止mplayer退出后写入导致程序崩溃
    signal(SIGPIPE, SIG_IGN); 

    // 以非阻塞方式打开管道
    int fifo_fd = open(MPLAYER_FIFO_PATH, O_WRONLY | O_NONBLOCK);
    if (fifo_fd >= 0) 
    {
        write(fifo_fd, cmd, strlen(cmd));
        write(fifo_fd, "\n", 1);
        close(fifo_fd);
    }
}

// 主函数
int main(void)
{
    //打开显示屏
    open_lcd();
    //打开触摸屏
    tou();
    // 初始化字体库
    Init_Font();
    // 提前加载音乐列表
    open_music();
    // 初始化播放状态
    play_status = 0; // 初始化为未播放状态
    current_music_idx = 0; // 初始化为第一首
    // 初始化相册相关变量
    pic_count = 0;
    current_pic_idx = 0;
    video_count = 0;
    current_video_idx = 0;
    album_sub_mode = 0;
    while(1) 
    {
        // 绘制登录界面
        login(); 
        int a, b;
        int mo = 0;
        while(1)
        {
            // 获取点击坐标
            get_pos(&a, &b);
            // 检查点击了哪里
            mo = check_login(a, b);
            // 如果点击了有效区域 (1=车主, 2=访客)，跳出等待循环
            if (mo == 1 || mo == 2)
            {
                break; 
            }
            printf("wuxiao\n");
        }
        // 选择进入不同模式
        if(mo == 1)
        {
            current_user_role = 1; // 标记为车主
            // 进入车主密码验证流程
            chezhu_pwd_flow();
        }
        else if(mo == 2)
        {
            // 进入访客模式
            printf("进入访客模式\n");
            current_user_role = 2;  // 标记当前身份为访客
            // 停留几秒后返回登录界面
            fill_background();
            Display_bold_characterX(300, 200, "欢迎访客", TEXT_COLOR, 2);
            sleep(1);
            // 2. 初始化数据 (复制车主模式的初始化逻辑)
            update_weather_data();  // 获取天气
            parse_weather_data();   // 解析天气
            current_right_mode = 0; // 设置为主页模式
            
            // 3. 显示主功能界面 (关键！)
            show_main_func_ui();
            
            // 4. 进入触摸交互循环 (关键！没有这一句就会退出)
            handle_main_func_touch();
        }

        // 当从车主模式或访客模式退出时，重置状态，准备下一次循环
        // 停止音乐
        system("killall -KILL mplayer > /dev/null 2>&1");
        system("killall -KILL madplay > /dev/null 2>&1");
        // 重置播放状态
        play_status = 0;
    }
    //释放字体库资源
    UnInit_Font();
    //关闭映射
    munmap(p, 800*480*4);
    //关闭显示屏幕
    close(lcd_fd);
    //关闭触摸屏
    close(touch_fd);
}