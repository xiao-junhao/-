"""Generate the Chinese project PDF from actual screenshot outputs.
This is an optional documentation utility, not part of the scene runtime.
"""
from pathlib import Path
import json
from xml.sax.saxutils import escape
from reportlab.pdfgen import canvas
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, Image, PageBreak
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_LEFT
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.pagesizes import A4

ROOT=Path(__file__).resolve().parents[1]
pdfmetrics.registerFont(TTFont('Song',r'C:\Windows\Fonts\simsun.ttc',subfontIndex=0))
pdfmetrics.registerFont(TTFont('Hei',r'C:\Windows\Fonts\simhei.ttf'))
INK=colors.HexColor('#26352c');MUTED=colors.HexColor('#626c60');GOLD=colors.HexColor('#a18140')
styles={
 'title':ParagraphStyle('title',fontName='Hei',fontSize=25,leading=34,textColor=INK,spaceAfter=12),
 'h1':ParagraphStyle('h1',fontName='Hei',fontSize=16,leading=23,textColor=INK,spaceBefore=10,spaceAfter=12),
 'h2':ParagraphStyle('h2',fontName='Hei',fontSize=12,leading=18,textColor=INK,spaceBefore=10,spaceAfter=7),
 'p':ParagraphStyle('p',fontName='Song',fontSize=10.5,leading=17,textColor=INK,spaceAfter=10,wordWrap='CJK'),
 'small':ParagraphStyle('small',fontName='Song',fontSize=9,leading=14,textColor=MUTED,spaceAfter=7,wordWrap='CJK'),
 'cell':ParagraphStyle('cell',fontName='Song',fontSize=9,leading=14,textColor=INK,wordWrap='CJK'),
}
story=[]
def p(text,style='p'):story.append(Paragraph(escape(text.replace('\u2212','-')),styles[style]))
def table(headers,rows,widths):
 data=[[Paragraph(escape(str(v)),styles['cell']) for v in row] for row in [headers]+rows]
 t=Table(data,colWidths=widths,repeatRows=1,hAlign='LEFT')
 t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),colors.HexColor('#e9eddf')),('GRID',(0,0),(-1,-1),0.4,colors.HexColor('#d3d9cb')),('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),8),('RIGHTPADDING',(0,0),(-1,-1),8),('TOPPADDING',(0,0),(-1,-1),7),('BOTTOMPADDING',(0,0),(-1,-1),7)]))
 story.append(t);story.append(Spacer(1,12))
def page():story.append(PageBreak())

p('静默附楼','title');p('The Quiet Annex / 第一视角低恐后室场景','h2')
p('计算机图形图像处理上机作业项目说明。通过重复走廊、冷暖灯光、缓坡和远处薄雾表现空置办公附楼；玩家保持自由移动与随时退出的控制权。')
p('技术：C++17 + OpenGL3.3 Core + GLAD + GLFW3.4 + GLM1.0.1。开发环境：Visual Studio2022 x64，MSVC19.44。','small')
p('任务要求与实现','h1')
table(['任务要求','实现'],[
 ('指定技术栈与禁止项','不使用游戏引擎、渲染框架、模型加载库；无外部图片、模型、纹理、音频或字体输入。'),
 ('独立着色器','4个.vert/.frag文件；Shader.h在运行时从磁盘读取、编译与链接。'),
 ('随机连通场景','23×23网格，DFS生成树、少量回路与候厅；不少于6条走廊，包含转角和分支。'),
 ('高低平地与坡道','连续高度函数连接0米与2.4米平层，坡道长13.6米。'),
 ('第一人称与约束','WASD、鼠标、圆形碰撞、细分移动和贴地高度，不能穿墙或飞出天花板。'),
 ('光照与雾','荧光面板对应点光源、距离衰减、网格遮挡近似及指数型距离雾。'),
 ('运行显示','标题周期刷新FPS与XYZ，右上角常显地图、朝向和坡道区域。'),
 ('说明与截图','本文包含氛围设计意图和8张真实OpenGL截图，另附源码、离线依赖和教程。'),
],[132,375])
p('所有图片均为程序实际运行输出。截图可用于说明文档，但C++程序不会加载它们。AI辅助编写后已完成真实编译、逻辑自检和图像核对。','small')

page();p('场景与渲染实现','h1')
p('布局和几何','h2')
p('每格宽3.4米。迭代深度优先搜索首先构造连通生成树，再打开少量相邻墙格形成回路，并增加两个候厅。外边界保持实心。开放格生成地板和吊顶三角形，只有开放与实心的交界生成墙。灯具、门板、把手和门牌均是代码顶点。')
p('h(x)=2.4×clamp((x−27.2)/13.6,0,1)。地面、墙顶和吊顶采用相同高度函数。相机眼高为h(x)+1.64米；玩家半径0.25米，移动细分至最长0.07米，分别尝试x/z轴移动，实现沿墙滑动。')
p('程序化材质','h2')
table(['表面','运行时算法'],[
 ('墙纸','周期竖纹与菱形距离函数叠加低频值噪声，表现旧纸面和污迹。'),
 ('地毯','高频哈希纤维、正弦织纹与多层噪声，产生粗糙度和磨损变化。'),
 ('吊顶与灯具','世界坐标网格、面板随机亮度及荧光条纹；没有加载亮斑图片。'),
 ('门牌与界面文字','5×7字形数组生成矩形顶点；不读取外部字体。'),
],[120,387])
p('光照、雾与地图','h2')
p('固定截图种子生成106盏灯，灯具和点光源来自同一位置数组；每帧选取最近16盏。衰减为1/(1+0.18d+0.11d²)，片元使用实际法线计算漫反射，网格采样减少隔墙透光。此处是轻量遮挡近似，不是物理面积光或完整阴影贴图。')
p('距离雾系数为1−exp(−(distance×0.038)^1.5)，随后做柔和色调映射和gamma校正。地图北向上，箭头显示相机位置与朝向，琥珀色带标记坡道。窗口标题每0.5秒刷新FPS和坐标。')

page();p('低恐氛围与验证','h1')
table(['氛围设计','设计意图与实现'],[
 ('重复走廊和门牌','让“似乎来过这里”的熟悉感与空间记忆产生冲突；使用相同材质和有限编号重复。'),
 ('暖光到冷光','用高低平层的灯色差异暗示进入另一段空置附楼，形成探索节奏。'),
 ('远处薄雾','将未知感集中在远处；保持近处地面和墙角可以辨识。'),
 ('局部微弱波动','灯面约0.948～0.992倍、点光约0.957～0.993倍连续变化，模拟老化灯具，避免强闪。'),
 ('封闭门与磨损','暗门暗示无法进入的房间；噪声色差表现长期空置，无血迹或强恐图像。'),
 ('自主控制','Esc释放鼠标、F10退出、地图常显；不使用追逐、尖叫或不可控镜头。'),
],[123,384])
p('实测结果','h2')
test=json.loads((ROOT/'docs/self-test.json').read_text())
table(['检查','结果'],[
 ('编译与渲染','Visual Studio2022 x64 Release成功；真实OpenGL3.3场景运行。'),
 ('随机布局',f"{test['seeds']}种不同布局全部连通，包含不少于6条走廊和分支。"),
 ('碰撞与坡道',f"{test['movementSteps']:,}次移动步骤；每种子3条跨地图路线、随机移动、贴地与外边界检查通过。"),
 ('截图验收','8个不同区域与视角；OpenGL错误数0；32,046个顶点，106盏灯。'),
],[123,384])
p('本机验证显卡：NVIDIA GeForce RTX4060 Laptop GPU。FPS是当时运行状态，不是对其他显卡的性能保证。原始记录位于docs/self-test.json和screenshots/capture-manifest.json。','small')

captions=[
 ('暖光入口候厅','近处暖色灯光建立视觉基准，墙纸、地毯、吊顶与荧光面板均为算法材质。右上角地图可辨认候厅、走廊、分支和坡道区域。','较亮的入口让玩家先适应移动与观察；空置感来自没有人物的熟悉办公空间。'),
 ('黄色重复走廊','狭长墙面、重复吊顶和转角形成后室的空间节奏，局部明暗来自真实灯距及遮挡近似。','以相似空间弱化方向记忆，增加轻微不安，不依赖突然事件。'),
 ('向上缓坡','从低平层望向连续抬升的地面与吊顶。灯具跟随天花板坡度，玩家无需跳跃即可进入高平层。','缓慢高差变化打破平直走廊的预期，同时保持路线连贯与可走通。'),
 ('高处回望下坡','从高平层看向低层，地板、墙顶及灯具采用一致的高度函数，坡口没有台阶裂隙。','回望时熟悉的暖光空间发生透视变化，以安静的陌生感取代惊吓。'),
 ('冷光候厅与分支','高平层候厅提供左右分支，灯光和地毯偏青，地图中的相机箭头与当前位置对应。','冷暖反差暗示另一段被遗弃的附楼，宽阔候厅也提供喘息和观察时间。'),
 ('远处灯光与薄雾','冷色灯带逐渐退入灰绿距离雾，近处通路仍然清楚。','让未知停留在远处，保留探索欲，不让玩家因全黑画面失去控制。'),
 ('带编号的封闭门','暗色门板、把手和编号由顶点构成。门位于碰撞墙面，不能穿过，也不会突出到可行走空间。','通过不可进入的房间制造悬念，重复编号带来似曾相识感。'),
 ('安静的尽头与转角','长走廊末端被雾和墙体遮蔽，灯距控制远近亮度，依然可以从地图判断方向。','以静止的未知收束体验，没有追逐、跳脸或突然强闪。'),
]
manifest=json.loads((ROOT/'screenshots/capture-manifest.json').read_text())
for i,(photo,description) in enumerate(zip(manifest['photos'],captions),1):
 page();title,detail,intent=description;p(f'图{i}  {title}','h1')
 p('真实OpenGL帧缓冲截图 / 固定种子20261207','small')
 image=Image(str(ROOT/'screenshots'/photo['file']),width=507,height=507*900/1440)
 story.append(image);story.append(Spacer(1,16))
 p('画面说明','h2');p(detail)
 p('氛围设计意图','h2');p(intent)
 p(f"相机：x={photo['x']:.2f}，y={photo['y']:.2f}，z={photo['z']:.2f}；yaw={photo['yaw']:.1f}°，pitch={photo['pitch']:.1f}°。",'small')
 p('截图由程序glReadPixels保存为TGA，随后无损转换为PNG；未合成或替换场景。正常运行采用WASD与鼠标，截图模式仅用于复现验收视角。','small')

page();p('运行与提交指南','h1')
for title,body in [
 ('第1步：解压并运行','保持目录完整，双击“运行后室.cmd”。成功标志：看到黄色走廊和右上角小地图。运行占用部分CPU/显卡，不访问网络。'),
 ('第2步：熟悉控制','WASD移动，鼠标转向，Shift慢走，Esc释放鼠标，R换地图，H隐藏提示，F12截图，F10退出。成功标志：地图箭头随相机变化，墙面阻止穿越。'),
 ('第3步：使用Visual Studio','打开TheQuietAnnex.sln，选择Release/x64，按Ctrl+Shift+B生成，再按F5。成功标志：bin/Release出现exe和shaders且场景正常运行。'),
 ('第4步：检查环境','需安装Visual Studio2022“使用C++的桌面开发”、Windows SDK和MSVC v143。缺少运行库时安装微软VC++x64运行库；缺少OpenGL3.3时更新官方显卡驱动。离线依赖均在vendor中。'),
 ('第5步：复现验收','release/TheQuietAnnex.exe --self-test进行逻辑验收；--seed 20261207复现布局；--capture screenshots自动保存8个视角。成功标志：自检PASS，截图参数glErrors为0。'),
 ('第6步：提交','将源码、本文档、环境教程和截图上传公开GitHub仓库。目标地址：https://github.com/xiao-junhao/- 。成功标志：未登录也能查看README和8张截图。腾讯文档链接及本人所在行需另行确认，不猜测或代填其他行。'),
]:p(title,'h2');p(body)
p('目录与来源','h2')
p('src和include为源码，shaders为独立GLSL，vendor为指定库，release为已编译程序，screenshots为真实截图，docs为说明和测试证据。详细步骤见README.md及docs/环境部署教程.md；第三方许可见THIRD_PARTY.md。')

def footer(c,doc):
 c.saveState();w,h=A4;c.setStrokeColor(colors.HexColor('#d9dece'));c.line(44,40,w-44,40)
 c.setFont('Song',8);c.setFillColor(MUTED);c.drawString(44,27,'静默附楼 / 计算机图形图像处理上机作业');c.drawRightString(w-44,27,str(doc.page));c.restoreState()

target=ROOT/'docs/项目说明.pdf'
doc=SimpleDocTemplate(str(target),pagesize=A4,leftMargin=44,rightMargin=44,topMargin=43,bottomMargin=53,title='静默附楼：第一视角低恐后室场景',author='The Quiet Annex')
doc.build(story,onFirstPage=footer,onLaterPages=footer)
print('Created:',target)
