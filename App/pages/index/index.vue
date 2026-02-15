<template>
	<view class="wrap">
		<view class="dev-area">

			<view class="dev-cart">
				<view class="">
					<view class="dev-name">温度</view>
					<image class="dev-logo" src="/static/Temp.png" mode=""></image>
				</view>
				<view class="dev-data">{{Temp}} ℃</view>
			</view>
			<view class="dev-cart">
				<view class="">
					<view class="dev-name">湿度</view>
					<image class="dev-logo" src="/static/Humi.png" mode=""></image>
				</view>
				<view class="dev-data">{{Humi}} %</view>
			</view>
			<view class="dev-cart">
				<view class="">
					<view class="dev-name">LED</view>
					<image class="dev-logo" src="/static/LED.png" mode=""></image>
				</view>
				<switch :checked="LED" @change="onLedSwitch" color="#aaffff"/>
			</view>
			<view class="dev-cart">
				<view class="">
					.........
				</view>
			</view>

		</view>

	</view>

</template>

<script>
	const {
		createCommonToken
	} = require('@/key.js')
	export default {
		data() {
			return {
				Temp: '',
				Humi: '',
				LED: true,
				token: '',
			}
		},
		onLoad() {
			const params = {
				access_key: 'pQ/MG8nw1UkPa3N9y93d49ZBYEMQrFeu0SYzR1CKpU19fai5MhKT24lePbOIfoj7',
				version: '2022-05-01',
				userid: '1000936',
			}
			this.token = createCommonToken(params);
		},
		onShow() {
			this.fetchDevData();
			setInterval(() => {
				this.fetchDevData();
			}, 3000)
		},
		methods: {
			fetchDevData() {
				uni.request({
					url: 'https://www.onenet.hk.chinamobile.com:2616/thingmodel/query-device-property', //仅为示例，并非真实接口地址。
					method: 'GET',
					data: {
						product_id: 'U8p34gbgmG',
						device_name: 'dev001'
					},
					header: {
						'Authorization': this.token //自定义请求头信息
					},
					success: (res) => {
						console.log(res.data);
						this.Temp = res.data.data[2].value;
						this.Humi = res.data.data[0].value;
						this.LED = res.data.data[1].value === 'true' ? true : false;
					}
				});
			},
			onLedSwitch(event) {
				console.log(event.detail.value);
				let value = event.detail.value;
				uni.request({
					url: 'https://www.onenet.hk.chinamobile.com:2616/thingmodel/set-device-property', //仅为示例，并非真实接口地址。
					method: 'POST',
					data: {
						product_id: 'U8p34gbgmG',
						device_name: 'dev001',
						params: {
							"LED": value
						}
					},
					header: {
						'Authorization': this.token //自定义请求头信息
					},
					success: () => {
						console.log('LED ' + (value ? 'ON' : 'OFF') + ' !');
					}
				});
			}

		}
	}
</script>

<style>
	.wrap {
		padding: 30rpx;

	}

	.dev-area {
		display: flex;
		justify-content: space-between;
		flex-wrap: wrap;
	}

	.dev-cart {
		height: 150rpx;
		width: 320rpx;
		border-radius: 30rpx;
		margin-top: 30rpx;
		display: flex;
		justify-content: space-around;
		align-items: center;
		box-shadow: 0 0 15rpx #ccc;
	}

	.dev-name {
		font-size: 25rpx;
		text-align: center;
		color: #6d6d6d;

	}

	.dev-logo {
		width: 70rpx;
		height: 70rpx;
		margin-top: 10rpx;
	}

	.dev-data {
		font-size: 50rpx;
		color: #6d6d6d;
	}

	.title {
		font-size: 36rpx;
		color: #00ffff;
	}
</style>