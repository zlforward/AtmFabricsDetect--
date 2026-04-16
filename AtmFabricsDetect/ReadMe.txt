========================================================================
    MICROSOFT FOUNDATION CLASS LIBRARY : AtmFabricsDetect Project Overview
========================================================================


AppWizard has created this AtmFabricsDetect DLL for you.  This DLL not only
demonstrates the basics of using the Microsoft Foundation classes but
is also a starting point for writing your DLL.

This file contains a summary of what you will find in each of the files that
make up your AtmFabricsDetect DLL.

AtmFabricsDetect.vcproj
    This is the main project file for VC++ projects generated using an Application Wizard.
    It contains information about the version of Visual C++ that generated the file, and
    information about the platforms, configurations, and project features selected with the
    Application Wizard.

AtmFabricsDetect.h
    This is the main header file for the DLL.  It declares the
    CAtmFabricsDetectApp class.

AtmFabricsDetect.cpp
    This is the main DLL source file.  It contains the class CAtmFabricsDetectApp.

AtmFabricsDetect.rc
    This is a listing of all of the Microsoft Windows resources that the
    program uses.  It includes the icons, bitmaps, and cursors that are stored
    in the RES subdirectory.  This file can be directly edited in Microsoft
    Visual C++.

res\AtmFabricsDetect.rc2
    This file contains resources that are not edited by Microsoft
    Visual C++.  You should place all resources not editable by
    the resource editor in this file.

AtmFabricsDetect.def
    This file contains information about the DLL that must be
    provided to run with Microsoft Windows.  It defines parameters
    such as the name and description of the DLL.  It also exports
    functions from the DLL.

/////////////////////////////////////////////////////////////////////////////
Other standard files:

StdAfx.h, StdAfx.cpp
    These files are used to build a precompiled header (PCH) file
    named AtmFabricsDetect.pch and a precompiled types file named StdAfx.obj.

Resource.h
    This is the standard header file, which defines new resource IDs.
    Microsoft Visual C++ reads and updates this file.

/////////////////////////////////////////////////////////////////////////////
Other notes:

AppWizard uses "TODO:" to indicate parts of the source code you
should add to or customize.

/////////////////////////////////////////////////////////////////////////////
无纺布检测程序
[10.1.1.1]: chaobeiying
初始交接版本
[10.1.1.2]: zhaoliang
 聚武升级
[10.1.1.3] zhaoliang  2022-01-23
增加针孔判断，针孔工位分类的白点设置为针孔类型
[10.1.1.4] zhaoliang  2022-01-23
处理错误类型为空的缺陷，管理层产品宽度单位修改为mm
[10.1.1.5] ZHJ      2022-03-11
通过产品类型文件中产品类型编号：1：无纺布，之前功能都不变  2：铜箔现场  ，调用深度学习静态库，通过缺陷配置文件加载不同缺陷名称，
加载不同的模板界面。
[10.1.1.6] ZHJ      2022-05-01
1、对于铭丰电子现场，修改使用左右拼接相机分开计算平均灰度后，亮暗缺陷多线程分别检测，节约检测时间。
[10.1.1.7] ZHJ      2022-05-05
1、对于铭丰电子现场，参数中增加使用单分条线程数参数，可以根据CPU使用率情况设置线程数目，增加的功能是通过对两张拼接的图像在拼接位置
分成两个区域，之后通过单分条设置的线程数目对于每一块区域进行分割，分割成对应的线程数目，节约测量时间。
2、对于铭丰电子现场，针孔工位直接报针孔，不要进行深度学习训练，只要报出缺陷，就报针孔
[10.1.1.8] ZHJ      2022-05-17
1、前景提取模块中增加判别灰度，最大宽度先进行灰度判别，如果不合适，则选用宽度依次类推的结果，直到符合条件的宽度为最终结果。
[10.1.1.9] ZHJ      2022-05-19
1、算法中缺陷检测增加使用分段区间判断像素值确定对应标定的分辨率进行标定。
[10.1.1.10] ZHJ      2022-05-19
1、算法中区域分辨率初始值为系统横纵向分辨率乘积。
[10.1.1.11] ZHJ      2022-05-20
1、算法中对于二次阈值提取增加开关，可以进行手动选择，默认情况为不使用。
[10.1.1.12] ZHJ      2022-05-23
1、单张图像不拼图检测跑通流程。
[10.1.1.13] ZHJ      2022-05-27
1、优化多张图像拼图检测的Bug,使用与相机图像和区域相交的方式分段分线程检测。
2、增加宽度标定的功能。
3、在指针拼图模块中，对于m_nAppType=4这一判断移到外面，防止检测后打开缺陷图导致图像是倒的。
4、在拼接图像模块中，修复因为图像宽度的压缩倍率导致的Bug;在屏蔽拼接区域模块中，修复因没有
对HObject变量进行初始化的Bug.
[10.1.1.14] ZHJ      2022-05-30
1、缺陷宽度和缺陷长度按照标定的缺陷分辨率开根号计算进行。
[10.1.1.15] ZHJ      2022-06-12
1、前景提取方式二中对于涂布灰度差为0时，则不进行灰度差判别，直接选取宽度最宽的两条边界作为产品边界。
[10.1.1.16] ZHJ      2022-07-04
1、在灰度提取前进行中间拼接区域的屏蔽，屏蔽方法中优化两边区域都进行屏蔽。
2、在不用多线程模式时，进行优化最终得到的区域为正确。
[10.1.1.17] ZHJ      2022-08-24
1、优化同一个线程中区域分成多个进行单个检测，可以用多个灰度进行检测。
[10.1.1.18] ZHJ      2022-08-25
1、通过材料灰度低和材料灰度高两个参数屏蔽不在此范围内的材料区域不做缺陷检测。
2、优化拼接图像函数中拼接像素问题。
3、在输出结果中增加输出两条产品边界的方法。
4、是否二次提取修改为，选择为是则使用DynThreshold算子进行二值化提取；选择为否则使用Threshold算子进行二值化提取。
[10.1.1.19] ZHJ      2022-09-17
1、增加对于各种相机各种情况返回对应的相机做白平衡的坐标和位置。
[10.1.1.19] ZL      2022-11-7
1、修改缺陷报出排序为对比度方式 错误结果返回使用nReserve[9]
[10.1.1.20] ZL      2022-11-10
1、二次检测使用对比度增强和角点提取方法 用于处理弱对比度缺陷的检测 比如说浅色划痕
2、增加了根据缺陷类型进行分段标注的方式 用来处理不同缺陷成像不同导致的与实际尺寸出入的问题
[10.1.1.20] ZL      2022-11-10
1、二次检测使用对比度增强和角点提取方法 用于处理弱对比度缺陷的检测 比如说浅色划痕
2、增加了根据缺陷类型进行分段标注的方式 用来处理不同缺陷成像不同导致的与实际尺寸出入的问题
[10.1.1.21] ZL      2023-03-04
1、张董增加僵丝检测方法
2、金宝pp膜增加红色logo和吸光材料缺陷类型 用来实现屏蔽不报警
[10.1.1.22] ZL      2023-03-13
1.增加增强图像输出功能 用来处理客户反馈的图像对比不明显问题
2.针对测量矩测量边缘的方式，增加选择最大边缘对的策略
3.增加跟系统增强显示的接口
[10.1.1.23] ZL      2023-03-15
1.增加图像非均匀性校正功能
[10.1.1.24] ZL      2023-03-17
1.增加图像整体增强和缺陷局部增强方式 
[10.1.1.25] ZL      2023-03-18
1.同类型缺陷按照尺寸区分类别设置 pp膜：孔洞和针孔 大鱼目和小鱼目 大杂质和小杂质 大胶粒和小胶粒
2.缺陷显示示意图名称通过算法返回的缺陷结构体的cResvered预留字段来进行赋值
[10.1.1.26] ZL      2023-03-24
1.膜类产品下 针孔工位使用训练模型进行分类
2.传统分类算法增加示意图显示缺陷名称
[10.1.2.27] ZL      2023-03-24
1.添加相机参数设置 与系统交互 切换规格的时候使用不同的相机参数
[10.1.2.28] ZL      2023-03-29
1.管理层缩放范围调整为cm单位 在算法中转换为像素单位
[10.1.2.29] ZL      2023-04-4
处理由于错误类型数量不足的导致针孔缺陷无法显示问题
[10.1.2.30] ZL      2023-04-10
修改局部阈值和全局阈值的最大范围
[10.1.2.31] ZL      2023-04-12
（1）校准压缩导致的缺陷尺寸误差
（2）增加与错误类型无关的分段区域标定方法
（3）优化位置分段的宽高面积的比例关系设定方法
[10.1.2.32] ZL      2023-04-15
（1）增加浅划痕的检测方法
[10.1.3.33] ZL      2023-04-20
（1）升级算法虚拟基接口
（2）材料收缩范围调整为左右都可设置
[10.1.3.34] ZL      2023-05-05
（1）针孔工位不做开运算
[10.1.3.35] ZL      2023-05-25
（1）s_ImagePixelRange结构体添加构造，析构，赋值函数
（2）修改区域收缩范围为mm单位
[10.1.3.36] ZL      2023-05-29
（1）增加盈华电子和联合铜箔客户名称 
（2）对小于1000的材料的特殊处理只针对铭丰
（3）区域面积重计算处理只针对联合铜箔
[10.1.3.36] ZL      2023-05-29
（1）增加盈华电子和联合铜箔客户名称 
（2）对小于1000的材料的特殊处理只针对铭丰
（3）区域面积重计算处理只针对联合铜箔
[10.1.3.37] ZL      2023-06-01  
（1）修改每个相机白平衡的坐标值计算，对某个相机完全被材料覆盖的情况做处理
（2）针对不拼图的情况输出结果直接返回输入指针
 (3) 针对相机不拼图的时候增加拼接视野计算
 [10.1.3.38] ZL      2023-06-21  
（1）处理传统算法黑白点判断逻辑问题
 [10.1.3.39] ZL      2023-06-21  
  盈华版本和米润、金宝版本合并
 [10.1.3.40] ZL      2023-06-27  
  对多线程的局部阈值方式 增加拼接区域屏蔽策略
 [10.1.3.41] ZL      2023-07-02 
 1.检测流程与系统白平衡状态联动，在启动白平衡准备状态后，只寻边不检测，待白平衡完成后再启动正常检测，用来处理换料中图像差异过大导致的误报
 [10.1.3.42] ZL      2023-07-11 
 1.计算拼接线时，使用拼接的左侧相机来计算拼接的像素
 2.增加深度学习缩放尺寸参数
 3.膜类产品也不进行开运算，来处理0.2mm也就是2个像素黑点的验证
 [10.1.3.43] ZL      2023-08-05
 1.增加分类裁切参数 缩放尺寸跟训练裁切尺寸一致
 2.增加针孔像素阈值参数，用来判断白点是否为针孔（瑕疵和针孔共存无分时打光下临时处理）
 [10.1.3.44] ZL      2023-08-12
 1.优化找边的时间
 2.增加语言设置，支持中文，英文和马来西亚语
  [10.1.3.45] ZL      2023-08-12
 1.启用二次提取来优化尺寸
   [10.1.3.46] ZL      2023-11-01
 1.合并盈华的代码，但未合并二次提取缩放局部阈值检测功能
 [10.1.3.49] ZL      2023-11-27
 1.增加尺寸判断逻辑
 [10.1.3.50] ZL      2023-11-29
 1.增加中心缺陷分类逻辑 处理一张图有多个缺陷导致的误分问题
