# MiSans 官方CDN分包TTF -> 高清字库图集(ASCII+游戏UI中文)
import glob,os
from PIL import Image,ImageDraw,ImageFont
from fontTools.ttLib import TTFont
chars=set(chr(c) for c in range(32,127))
ui="猎匕存折厨蝴蝶斧锯铲竿相滑板瓶苹排藤铁快捷格去第帐篷床书相机鱼竿滑板斧头锯子铲子菜刀猎刀砍刀匕首生存折厨蝴蝶苹果牛排藤条点物品再点快捷栏格子放进去背包菜单继续退出设置声音画面操作角色名字选择男女开始公告更新下载安装检查加载世界点击进入游戏版本同意以后现在大补丁强制失败重试离线欢迎山谷砍树钓鱼做饭画画什么都不做慢慢待着正在准备自然工具营地生成马上就好有大版本字体小字无框沉浸式左上右天时分秒春夏秋冬雪雨风云星月阳光草地森林河流水山石头木头火烤肉盐油锅碗盘杯茶酒咖啡面包蛋糕水果蔬菜胡萝卜土豆南瓜蘑菇花草树叶鸟兔鹿熊狼鸭鱼蟹虾贝壳珍珠金银铜钻石工具锤镐弓箭枪子弹药箱包袋绳子布皮毛骨头牙齿爪子尾巴眼睛耳朵鼻子嘴巴手脚身体衣服帽子鞋子眼镜手表手机电脑电视冰箱空调洗衣机汽车自行车船飞机火车路桥房子门窗桌椅床柜灯镜子钥匙锁钱卡票纸笔本子画架颜料刷子相机照片视频音乐歌声笑哭开心难过累饿渴冷热痛痒麻酸甜苦辣咸香臭美丑好坏大小多少高低长短粗细软硬轻重快慢远近前后左右上下里外中间旁边对面附近远处这里那里哪里谁什么为什么怎么多少几第个只条张把件双对群些点分秒时天周月年春夏秋冬今明昨晚早午夜晴阴多云雾霜冰雪雨雷电风虹霞光影暗亮黑白红橙黄绿青蓝紫粉灰棕金银色Shuttleforge Cut点击进入游戏检查更新公告版本下载安装完成失败重试请稍候加载世界中大需要同意现在以后再说离线可继续游玩欢迎来到山谷新修复内容背包物品栏菜单继续退出设置声音画面操作角色名字选择男女开始早晨睡得很好帐篷床边坐下躺下站起钓鱼砍树挖土做饭画画拍照录像联机朋友房间聊天对讲地图季节春夏秋冬天时分秒进度正在准备资源地形树木工具刀具营地道具声音马上好强制小补丁必须同意更新到最新已是服务器无法连接允许单机公告栏详情关闭确认取消返回主页账号登录游客协议隐私政策健康游戏忠告抵制不良游戏拒绝盗版注意自我保护谨防受骗上当适度益脑沉迷伤身合理安排时间享受健康生活。：，。！？、（）【】·—…「」『』《》%+-/0123456789"
ui+="觉桶独舟按桩看牌摘吃蒜羊薯篮笼暖柴堆喝清凉煮汤静编松干够了里备埋进星今晚用还做好你他们她没能会想知道东西南北试装卸贴纸肤迎空手和住各原宝渐变爱太波浪套"
ui+="吧吗呢啊哦呀嗯啦嘛么哪您咱这那每某其及或但而如果因为所以虽然然后已经正在将要可以应该需要希望喜欢觉得认为发现开始结束继续停止打开关闭离开回来出去上去下来过来过去起来出来进来问题事情时候地方家人孩子老师学生工作学习今天明天昨天上午下午晚上早上中午现在以前以后最近经常有时总是从来真的非常特别比较更加最更太挺棒酷漂亮好看好吃好玩有趣快乐幸福平安健康安全小心注意重要主要其他另外比如例如等等之类方面方式方法原因结果情况变化发展提高增加减少改变完成实现提供支持帮助解决处理参加活动比赛奖励礼物免费限时开启维护升级修复优化新增调整删除恢复备份数据账号密码登录注册验证成功错误提示警告信息消息通知说明规则条件要求限制范围内容功能系统设备网络连接断开重新尝试稍后片刻等待耐心感谢理解配合祝愿大家玩家节日生日新年圣诞中秋国庆春节元宵端午清明重阳除夕假期周末周一周二周三周四周五周六周日星期礼拜月份日期几点半刻钟小时分钟秒钟晴朗阴天打雷闪电彩虹日出日落月亮银河宇宙地球中国北京上海广州深圳大连旅顺河边湖边海边草原沙漠雪山岛屿村庄城市街道公园学校医院商店市场饭店旅馆机场车站码头桥梁隧道公路铁路"
ui+="遇碰听懂明白清楚简单容易困难麻烦方便便宜贵重紧要急忙快快早早晚晚刚刚刚才立刻突然忽然渐渐终于到底究竟难道果然居然竟然偏偏反而何况况且而且并且还是要么无论不管只要只有除非免得省得与其不如宁可甚至尤其格外分外十分万分无比极其相当稍微略微几许若干一切所有全部整个半天整天整夜半夜凌晨清晨傍晚黄昏深夜午夜今夜明早昨夜前天后天上周下周上月下月去年明年今年年初年底月初月底平时平常通常往往偶尔偶然必然肯定也许大概恐怕难怪"
ui+="目标→"
ui+="带拿给让被向跟又走买卖送收借欠付挣赚丢找寻忘记赢输推拉抱扛抬搬运陪守盯瞧瞅闻摸撞摔跌爬跳跑醒梦喊叫唱舞写读敢曾却仍倒仅净共此彼样般似纵即使由者随先次际逐"
ui+="互档蹬刹转陡挤旧键置收坡面拒预影鬼骑滑行停稳拐弯加速减速"
ui+="抛浮咬钩鲫鲤鲈鳟斤岸朝久甩饵沉克两断" # 钓鱼:抛竿/浮漂/咬钩/鱼种/斤两
chars|=set(ui)
chars=sorted(chars,key=lambda c:ord(c))
fonts=[]
for p in sorted(glob.glob("fonts/misans/*.ttf")):
    try:
        f=TTFont(p,lazy=True)
        cmap=f.getBestCmap()
        fonts.append((p,set(cmap.keys())))
    except Exception as e:
        print("skip",p,e)
print("font subsets",len(fonts),"chars",len(chars))
CELL=64;COLS=32;ROWS=(len(chars)+COLS-1)//COLS
W,H=COLS*CELL,ROWS*CELL
img=Image.new("L",(W,H),0)
draw=ImageDraw.Draw(img)
adv=[]
missing=[]
cache={}
for i,ch in enumerate(chars):
    cp=ord(ch)
    path=None
    for p,cmap in fonts:
        if cp in cmap:path=p;break
    if not path:
        missing.append(ch);adv.append(0.5);continue
    if path not in cache:cache[path]=ImageFont.truetype(path,44)
    font=cache[path]
    x=(i%COLS)*CELL;y=(i//COLS)*CELL
    bbox=draw.textbbox((0,0),ch,font=font)
    w=bbox[2]-bbox[0]
    # 基线对齐:锚点为ascender线,y-4使大写字顶落在格内y+8(与旧版一致),
    # 句点/逗号/小写下伸部按真实基线落位(旧版y+8-bbox[1]把每字顶对齐,句点浮到字顶)
    draw.text((x+(CELL-w)//2-bbox[0],y-4),ch,font=font,fill=255)
    adv.append(round(max(0.25,min(1.0,(w+6)/52.0)),3))
print("missing",missing)
os.makedirs("engine/src",exist_ok=True)
with open("engine/src/font_atlas2.h","w") as f:
    f.write("// MiSans (Xiaomi, free commercial use, attribution: Font by MiSans) high-res atlas\n")
    f.write(f"static const int FONT2_COLS={COLS},FONT2_ROWS={ROWS},FONT2_CELL={CELL},FONT2_N={len(chars)};\n")
    f.write("static const unsigned int FONT2_CODES[]={"+",".join(str(ord(c)) for c in chars)+"};\n")
    f.write("static const float FONT2_ADV[]={"+",".join(str(a) for a in adv)+"};\n")
    data=img.tobytes()
    f.write(f"static const unsigned char FONT2_ATLAS[{len(data)}]={{\n")
    for k in range(4):
        f.write(f'#include "font_atlas2_{k}.h"\n')
    f.write("};\n")
    q=(len(data)+3)//4
    for k in range(4):
        with open(f"engine/src/font_atlas2_{k}.h","w") as g:
            g.write(",".join(str(b) for b in data[k*q:(k+1)*q])+",\n")
print("atlas",W,H,"bytes",len(data))
