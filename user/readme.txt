三部分
1.擦除    2.写    3.读
写之前一定要擦除
写入地址如何确定
原则：写入的地址不能和程序的空间冲突
	1.知道程序占用了多少空间
		Program Size: Code=4372 RO-data=356 RW-data=52 ZI-data=1044  
		ROM(flash) Size=Code+RO-Data+RW-Data
		4372+356+52=0x12AC
	2.写入的地址>(0x0800 0000+0x12AC)
	3.在(0x0800 0000+0x12AC)之后，找一个整页的首地址 最近的是0x0800 1800



实验步骤
1.通过按键1写入待保存的数据 STM32 FLASH TEST;
2.通过按键2读取存储的数据
3.验证数据写入和读取的是否一致
4.设备断电，通过按键2读取存储的数据，确认数据是否是之前存储的

//设置FLASH 保存地址(必须为偶数，且其值要大于本代码所占用FLASH的大小+0X08000000)  小于0x08000000+512k

注意
根据自己的芯片容量更改
#define STM32_FLASH_SIZE 512 	 		      //所选STM32的FLASH容量大小(单位为K)
E:\2.MDK5\ARM\ARMCC\bin\fromelf.exe --bin -o .\Objects\Demo.bin .\Objects\Demo.axf




