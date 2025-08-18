#ifndef _INCLUDE_REMOTE_H_
#define _INCLUDE_REMOTE_H_

#include <string>
#include <QString>

using namespace std;

class Remote{
public:
        string areaId;                /**车道号**/
        string laneId;                /**21位国标**/
        string provinceId;            /**广东省44**/
        string sectionId;             /**11位国标**/
        string stationId;             /**14位国标**/
        string stationName;           /**当前站名**/
        string sysTime;               /**服务器时间**/

        string eventDescribe;         /**特情描述**/
        string exListId;              /**当前车辆交易唯一标识ID**/
        QString SpecialEventNo;        /**特情唯一编码**/
        string roomId;                /**对讲房间登录号**/
        string publishStreamId;       /**特情终端推流ID**/
        string pullStreamId;          /**WEB或者手机推流ID**/

        string vehicleId;             /**车牌编码如"粤A12345_1"**/
        string vehPlate;              /**特情车牌号码**/
        string vehPlateColor;         /**车牌颜色**/

        string enStationName;         /**入口收费站名称**/
        string payMethod;             /**支付方式, 1-ETC卡 2-移动支付 3-混合支付(用户自选)**/
        string Method;                /**支付方式, 1-ETC卡 2-移动支付 3-混合支付(用户自选)**/
        string fee;                   /**通行费金额**/
        string qrCode;                /**支付二维码, 移动支付必填**/
        string payResult;             /**支付结果, ETC 卡支付必填, 0表示成功**/

        string cpuCardSnNo;			  /**ETC卡号**/
        string cardMethod;			  /**写卡: 1-重取TAC 2-清入口信息**/
        string card0019;			  /**清0019相关内容**/

        string showText;             /**界面文字显示内容，为空则终端界面不变, 若不为空，则显示接口默认界面，并显示showText**/
        string voiceContent;         /**语音播报内容, 若为空,终端播报默认语音**/
};

#endif
