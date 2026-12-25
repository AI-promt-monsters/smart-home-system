(() => {
	'use strict';

	const DEVICE_TYPES = {
		light: 'Лампа',
		heater: 'Обогреватель',
		air_conditioner: 'Кондиционер',
		alarm: 'Сигнализация'
	};
	const SENSOR_TYPES = {
		temperature: 'Температура',
		humidity: 'Влажность',
		motion: 'Движение',
		light: 'Освещённость'
	};
	const SENSOR_UNITS = {
		temperature: '°C',
		humidity: '%',
		light: 'лк'
	};
	const EXTRA_LABELS = {
		brightness: 'Яркость',
		target_temp: 'Целевая температура',
		mode: 'Режим',
		armed: 'Под охраной'
	};

	const state = {
		devices: [],
		sensors: [],
		scenarios: [],
		energy: null,
		polling: null,
		refreshQueued: null,
		noticeTimer: null,
		offlineNoticeVisible: false,
		signatures: new Map()
	};

	const elements = {
		connection: document.getElementById('connection-status'),
		connectionLabel: document.getElementById('connection-label'),
		notifications: document.getElementById('notifications'),
		devices: document.getElementById('devices-list'),
		sensors: document.getElementById('sensors-list'),
		scenarios: document.getElementById('scenarios-list'),
		energy: document.getElementById('energy-list'),
		deviceCount: document.getElementById('device-count'),
		sensorCount: document.getElementById('sensor-count'),
		scenarioCount: document.getElementById('scenario-count'),
		totalPower: document.getElementById('total-power'),
		energyTotal: document.getElementById('energy-total'),
		deviceForm: document.getElementById('device-form'),
		sensorForm: document.getElementById('sensor-form'),
		scenarioForm: document.getElementById('scenario-form'),
		scenarioSensor: document.getElementById('scenario-sensor'),
		scenarioOperator: document.getElementById('scenario-operator'),
		scenarioThreshold: document.getElementById('scenario-threshold'),
		thresholdField: document.getElementById('threshold-field'),
		targetMode: document.getElementById('scenario-target-mode'),
		targetValue: document.getElementById('scenario-target-value'),
		targetField: document.getElementById('target-field'),
		targetLabel: document.getElementById('target-label'),
		scenarioHint: document.getElementById('scenario-form-hint'),
		scenarioSubmit: document.getElementById('scenario-submit')
	};

	function showNotice(message, kind = 'success') {
		if (state.noticeTimer) {
			window.clearTimeout(state.noticeTimer);
		}
		const notice = document.createElement('div');
		notice.className = `notice${kind === 'error' ? ' error' : kind === 'info' ? ' info' : ''}`;
		notice.textContent = message;
		elements.notifications.replaceChildren(notice);
		state.noticeTimer = window.setTimeout(() => {
			if (notice.isConnected) {
				notice.remove();
			}
		}, 6000);
	}

	function setConnection(online, message) {
		elements.connection.classList.toggle('is-online', online);
		elements.connection.classList.toggle('is-offline', !online);
		elements.connectionLabel.textContent = message;
		if (!online && !state.offlineNoticeVisible) {
			showNotice('Сервер недоступен. Проверьте, что smart-home.exe запущен.', 'error');
			state.offlineNoticeVisible = true;
		} else if (online && state.offlineNoticeVisible) {
			state.offlineNoticeVisible = false;
			showNotice('Соединение с сервером восстановлено.', 'success');
		}
	}

	async function requestJson(url, options = {}) {
		let response;
		try {
			response = await fetch(url, {
				...options,
				headers: {
					...(options.body ? { 'Content-Type': 'application/json' } : {}),
					...(options.headers || {})
				}
			});
		} catch (error) {
			const networkError = new Error('Не удалось связаться с сервером. Проверьте подключение и повторите попытку.');
			networkError.name = 'NetworkError';
			throw networkError;
		}

		const text = await response.text();
		let body = null;
		if (text) {
			try {
				body = JSON.parse(text);
			} catch {
				body = null;
			}
		}
		if (!response.ok) {
			const detail = body && typeof body.error === 'string'
				? body.error
				: `Сервер ответил с ошибкой ${response.status}.`;
			const httpError = new Error(detail);
			httpError.status = response.status;
			throw httpError;
		}
		if (text && body === null) {
			throw new Error('Сервер вернул ответ в неожиданном формате.');
		}
		return body;
	}

	function postJson(url, data) {
		return requestJson(url, { method: 'POST', body: JSON.stringify(data) });
	}

	function isRecord(value) {
		return value !== null && typeof value === 'object' && !Array.isArray(value);
	}

	function idOf(item) {
		return item && item.id !== undefined && item.id !== null ? String(item.id) : '';
	}

	function setSignature(key, value) {
		const signature = JSON.stringify(value);
		if (state.signatures.get(key) === signature) {
			return false;
		}
		state.signatures.set(key, signature);
		return true;
	}

	function emptyMessage(container, message) {
		const text = document.createElement('p');
		text.className = 'empty-state';
		text.textContent = message;
		container.replaceChildren(text);
	}

	function makeCard(title, subtitle, id, stateText, stateClass) {
		const card = document.createElement('article');
		card.className = 'item-card';
		const top = document.createElement('div');
		top.className = 'card-top';
		const titleGroup = document.createElement('div');
		const heading = document.createElement('h3');
		heading.className = 'card-title';
		heading.textContent = title;
		const type = document.createElement('p');
		type.className = 'card-type';
		type.textContent = subtitle;
		titleGroup.append(heading, type);
		const pill = document.createElement('span');
		pill.className = `state-pill ${stateClass || ''}`.trim();
		pill.textContent = stateText;
		top.append(titleGroup, pill);
		card.append(top);
		const identifier = document.createElement('div');
		identifier.className = 'card-id';
		identifier.textContent = `ID: ${id || '—'}`;
		card.append(identifier);
		return card;
	}

	function appendDetail(container, label, value) {
		const row = document.createElement('div');
		row.className = 'detail-row';
		const name = document.createElement('span');
		name.textContent = label;
		const content = document.createElement('strong');
		content.textContent = String(value);
		row.append(name, content);
		container.append(row);
	}

	function renderDevices() {
		elements.deviceCount.textContent = String(state.devices.length);
		const signature = state.devices.map(device => [device.id, device.name, device.type, device.enabled, device.brightness, device.target_temp, device.mode, device.armed]);
		if (!setSignature('devices', signature)) return;
		if (state.devices.length === 0) {
			emptyMessage(elements.devices, 'Устройства пока не добавлены.');
			return;
		}

		const fragment = document.createDocumentFragment();
		for (const device of state.devices) {
			const id = idOf(device);
			const enabled = device.enabled === true;
			const card = makeCard(
				typeof device.name === 'string' ? device.name : 'Устройство',
				DEVICE_TYPES[device.type] || String(device.type || 'Неизвестный тип'),
				id,
				enabled ? 'Включено' : 'Выключено',
				enabled ? 'is-on' : ''
			);
			const details = document.createElement('div');
			details.className = 'card-details';
			for (const [key, value] of Object.entries(device)) {
				if (['id', 'name', 'type', 'enabled'].includes(key) || value === null || typeof value === 'object') continue;
				const displayValue = typeof value === 'boolean' ? (value ? 'Да' : 'Нет') : value;
				appendDetail(details, EXTRA_LABELS[key] || key, displayValue);
			}
			if (details.childElementCount > 0) card.append(details);

			const actions = document.createElement('div');
			actions.className = 'card-actions';
			const onButton = document.createElement('button');
			onButton.className = 'button button-on';
			onButton.type = 'button';
			onButton.textContent = 'Включить';
			onButton.disabled = enabled || !id;
			onButton.addEventListener('click', () => changeDeviceState(id, true, onButton));
			const offButton = document.createElement('button');
			offButton.className = 'button button-off';
			offButton.type = 'button';
			offButton.textContent = 'Выключить';
			offButton.disabled = !enabled || !id;
			offButton.addEventListener('click', () => changeDeviceState(id, false, offButton));
			actions.append(onButton, offButton);
			card.append(actions);
			fragment.append(card);
		}
		elements.devices.replaceChildren(fragment);
	}

	function readingText(sensor) {
		if (!sensor || sensor.reading === null || sensor.reading === undefined) return 'Нет данных';
		if (sensor.type === 'motion') {
			if (!isRecord(sensor.reading) || typeof sensor.reading.motion !== 'boolean') return 'Нет данных';
			return sensor.reading.motion ? 'Движение обнаружено' : 'Движения нет';
		}
		if (!isRecord(sensor.reading) || typeof sensor.reading.value !== 'number' || !Number.isFinite(sensor.reading.value)) {
			return 'Нет данных';
		}
		return sensor.reading.value.toLocaleString('ru-RU', { maximumFractionDigits: 1 });
	}

	function renderSensors() {
		elements.sensorCount.textContent = String(state.sensors.length);
		const signature = state.sensors.map(sensor => [sensor.id, sensor.name, sensor.type, sensor.active, sensor.reading, sensor.unit]);
		if (!setSignature('sensors', signature)) return;
		if (state.sensors.length === 0) {
			emptyMessage(elements.sensors, 'Датчики пока не добавлены.');
			return;
		}

		const fragment = document.createDocumentFragment();
		for (const sensor of state.sensors) {
			const active = sensor.active === true;
			const card = makeCard(
				typeof sensor.name === 'string' ? sensor.name : 'Датчик',
				SENSOR_TYPES[sensor.type] || String(sensor.type || 'Неизвестный тип'),
				idOf(sensor),
				active ? 'Активен' : 'Неактивен',
				active ? 'is-active' : 'is-disabled'
			);
			const metric = document.createElement('div');
			metric.className = 'metric-value';
			const reading = readingText(sensor);
			metric.textContent = reading;
			if (sensor.type !== 'motion' && reading !== 'Нет данных') {
				const unitText = typeof sensor.unit === 'string' && sensor.unit.length > 0
					? sensor.unit
					: SENSOR_UNITS[sensor.type] || '';
				if (unitText) {
					const unit = document.createElement('small');
					unit.textContent = ` ${unitText}`;
					metric.append(unit);
				}
			}
			card.append(metric);
			fragment.append(card);
		}
		elements.sensors.replaceChildren(fragment);
	}

	function triggerDescription(scenario) {
		const trigger = scenario.trigger || {};
		const sensor = state.sensors.find(item => idOf(item) === String(trigger.sensor_id));
		const sensorName = sensor && typeof sensor.name === 'string' ? sensor.name : `датчик ${trigger.sensor_id || '—'}`;
		if (trigger.operator === 'motion_detected') return `Движение: ${sensorName}`;
		const operator = trigger.operator === '>=' ? '≥' : trigger.operator === '<=' ? '≤' : String(trigger.operator || '?');
		return `${sensorName} ${operator} ${trigger.value ?? '—'}${sensor && (sensor.unit || SENSOR_UNITS[sensor.type]) ? ` ${sensor.unit || SENSOR_UNITS[sensor.type]}` : ''}`;
	}

	function actionDescription(scenario) {
		const action = scenario.action || {};
		const verb = action.type === 'turn_on' ? 'Включить' : action.type === 'turn_off' ? 'Выключить' : 'Действие';
		if (action.target_id !== undefined) {
			const device = state.devices.find(item => idOf(item) === String(action.target_id));
			return `${verb}: ${device && device.name ? device.name : `устройство ${action.target_id}`}`;
		}
		return `${verb}: все устройства «${DEVICE_TYPES[action.target_type] || action.target_type || 'неизвестного типа'}»`;
	}

	function renderScenarios() {
		elements.scenarioCount.textContent = String(state.scenarios.length);
		const signature = state.scenarios.map(scenario => [scenario.id, scenario.name, scenario.enabled, scenario.trigger, scenario.action, scenario.condition]);
		if (!setSignature('scenarios', signature)) return;
		if (state.scenarios.length === 0) {
			emptyMessage(elements.scenarios, 'Сценарии пока не созданы.');
			return;
		}

		const fragment = document.createDocumentFragment();
		for (const scenario of state.scenarios) {
			const enabled = scenario.enabled === true;
			const card = makeCard(
				typeof scenario.name === 'string' ? scenario.name : 'Сценарий',
				`Триггер: ${triggerDescription(scenario)}`,
				idOf(scenario),
				enabled ? 'Включён' : 'Отключён',
				enabled ? 'is-on' : 'is-disabled'
			);
			const details = document.createElement('div');
			details.className = 'card-details';
			appendDetail(details, 'Действие', actionDescription(scenario));
			if (scenario.condition && scenario.condition.device_state) {
				appendDetail(details, 'Условие', scenario.condition.device_state === 'on' ? 'Устройство включено' : 'Устройство выключено');
			}
			card.append(details);

			const button = document.createElement('button');
			button.className = `button ${enabled ? 'button-secondary' : 'button-on'}`;
			button.type = 'button';
			button.textContent = enabled ? 'Отключить сценарий' : 'Включить сценарий';
			button.addEventListener('click', () => changeScenarioState(idOf(scenario), !enabled, button));
			const actions = document.createElement('div');
			actions.className = 'card-actions';
			actions.append(button);
			card.append(actions);
			fragment.append(card);
		}
		elements.scenarios.replaceChildren(fragment);
	}

	function setWattDisplay(element, value) {
		element.replaceChildren(document.createTextNode(`${value} `));
		const unit = document.createElement('small');
		unit.textContent = 'Вт';
		element.append(unit);
	}

	function renderEnergy() {
		const energy = state.energy;
		if (!energy || typeof energy.total_watts !== 'number' || !isRecord(energy.per_device)) {
			setWattDisplay(elements.totalPower, '—');
			setWattDisplay(elements.energyTotal, '—');
			emptyMessage(elements.energy, 'Данные о мощности пока недоступны.');
			return;
		}

		const total = energy.total_watts.toLocaleString('ru-RU', { maximumFractionDigits: 1 });
		setWattDisplay(elements.totalPower, total);
		setWattDisplay(elements.energyTotal, total);

		const entries = Object.entries(energy.per_device);
		if (entries.length === 0) {
			emptyMessage(elements.energy, 'Пока нет устройств для расчёта мощности.');
			return;
		}

		const fragment = document.createDocumentFragment();
		for (const [id, watts] of entries) {
			const device = state.devices.find(item => idOf(item) === id);
			const row = document.createElement('div');
			row.className = 'energy-item';
			const name = document.createElement('span');
			name.className = 'energy-item-name';
			name.textContent = device && device.name ? device.name : `Устройство ${id}`;
			const value = document.createElement('strong');
			value.className = 'energy-item-value';
			value.textContent = `${typeof watts === 'number' ? watts.toLocaleString('ru-RU') : '—'} Вт`;
			row.append(name, value);
			fragment.append(row);
		}
		elements.energy.replaceChildren(fragment);
	}

	function replaceOptions(select, options, placeholder, preferredValue) {
		const signature = JSON.stringify([placeholder, options]);
		if (select.dataset.signature === signature) {
			return;
		}
		const previousValue = preferredValue ?? select.value;
		const fragment = document.createDocumentFragment();
		if (placeholder) {
			const empty = document.createElement('option');
			empty.value = '';
			empty.textContent = placeholder;
			fragment.append(empty);
		}
		for (const optionData of options) {
			const option = document.createElement('option');
			option.value = String(optionData.value);
			option.textContent = optionData.label;
			fragment.append(option);
		}
		select.replaceChildren(fragment);
		select.dataset.signature = signature;
		if (options.some(option => String(option.value) === previousValue)) {
			select.value = previousValue;
		}
	}

	function syncScenarioForm() {
		const previousSensor = elements.scenarioSensor.value;
		const sensors = state.sensors.filter(sensor => idOf(sensor));
		replaceOptions(elements.scenarioSensor, sensors.map(sensor => ({
			value: idOf(sensor),
			label: `${sensor.name || SENSOR_TYPES[sensor.type] || 'Датчик'} · ${SENSOR_TYPES[sensor.type] || sensor.type} · ID ${idOf(sensor)}`
		})), sensors.length ? 'Выберите датчик' : 'Сначала добавьте датчик', previousSensor);

		const selectedSensor = sensors.find(sensor => idOf(sensor) === elements.scenarioSensor.value);
		const isMotionSensor = selectedSensor && selectedSensor.type === 'motion';
		const triggerOptions = isMotionSensor
			? [{ value: 'motion_detected', label: 'Обнаружено движение' }]
			: [{ value: '>=', label: 'Значение не ниже порога' }, { value: '<=', label: 'Значение не выше порога' }];
		const previousOperator = elements.scenarioOperator.value;
		replaceOptions(elements.scenarioOperator, triggerOptions, null, previousOperator);
		const isMotionTrigger = elements.scenarioOperator.value === 'motion_detected';
		elements.thresholdField.hidden = isMotionTrigger;
		elements.scenarioThreshold.disabled = isMotionTrigger || sensors.length === 0;
		elements.scenarioThreshold.required = !isMotionTrigger;

		const targetMode = elements.targetMode.value;
		const deviceIds = state.devices.filter(device => idOf(device));
		let targetOptions;
		if (targetMode === 'id') {
			elements.targetLabel.textContent = 'Устройство';
			targetOptions = deviceIds.map(device => ({
				value: idOf(device),
				label: `${device.name || DEVICE_TYPES[device.type] || 'Устройство'} · ${DEVICE_TYPES[device.type] || device.type} · ID ${idOf(device)}`
			}));
		} else {
			elements.targetLabel.textContent = 'Тип устройства';
			const types = [...new Set(deviceIds.map(device => device.type).filter(type => DEVICE_TYPES[type]))];
			targetOptions = types.map(type => ({ value: type, label: DEVICE_TYPES[type] }));
		}
		const previousTarget = elements.targetValue.value;
		replaceOptions(elements.targetValue, targetOptions,
			targetOptions.length ? 'Выберите цель' : 'Нет подходящих устройств', previousTarget);

		const canCreate = sensors.length > 0 && Boolean(selectedSensor) && targetOptions.length > 0;
		elements.scenarioSensor.disabled = sensors.length === 0;
		elements.scenarioOperator.disabled = sensors.length === 0;
		elements.targetMode.disabled = deviceIds.length === 0;
		elements.targetValue.disabled = targetOptions.length === 0;
		elements.scenarioSubmit.disabled = !canCreate;
		elements.scenarioForm.classList.toggle('is-blocked', !canCreate);
		if (sensors.length === 0) {
			elements.scenarioHint.textContent = 'Добавьте датчик, чтобы создать сценарий.';
		} else if (deviceIds.length === 0) {
			elements.scenarioHint.textContent = 'Добавьте устройство, чтобы создать сценарий.';
		} else if (targetOptions.length === 0) {
			elements.scenarioHint.textContent = 'Для выбранного режима нет доступной цели.';
		} else {
			elements.scenarioHint.textContent = 'Сценарий проверяется автоматически примерно раз в секунду.';
		}
	}

	async function loadEndpoint(url, accept) {
		const data = await requestJson(url, { cache: 'no-store' });
		if (!accept(data)) throw new Error(`Некорректный ответ API: ${url}`);
		return data;
	}

	async function refreshData() {
		if (state.polling) {
			if (!state.refreshQueued) {
				const currentPoll = state.polling;
				state.refreshQueued = currentPoll.then(
					() => {
						state.refreshQueued = null;
						return refreshData();
					},
					() => {
						state.refreshQueued = null;
						return refreshData();
					}
				);
			}
			return state.refreshQueued;
		}
		state.polling = (async () => {
		const tasks = [
			loadEndpoint('/api/devices', Array.isArray),
			loadEndpoint('/api/sensors', Array.isArray),
			loadEndpoint('/api/scenarios', Array.isArray),
			loadEndpoint('/api/energy/summary', data => isRecord(data) && typeof data.total_watts === 'number' && isRecord(data.per_device))
		];
		const results = await Promise.allSettled(tasks);
		let failures = 0;
		const errors = [];
		if (results[0].status === 'fulfilled') state.devices = results[0].value;
		else { failures++; errors.push(results[0].reason); }
		if (results[1].status === 'fulfilled') state.sensors = results[1].value;
		else { failures++; errors.push(results[1].reason); }
		if (results[2].status === 'fulfilled') state.scenarios = results[2].value;
		else { failures++; errors.push(results[2].reason); }
		if (results[3].status === 'fulfilled') state.energy = results[3].value;
		else { failures++; errors.push(results[3].reason); }

		renderDevices();
		renderSensors();
		renderScenarios();
		renderEnergy();
		syncScenarioForm();

		if (failures === tasks.length) {
			setConnection(false, 'Сервер недоступен');
		} else if (failures > 0) {
			setConnection(false, 'Часть данных временно недоступна');
			if (!state.offlineNoticeVisible) {
				showNotice(errors[0] instanceof Error ? errors[0].message : 'Не удалось загрузить часть данных.', 'error');
			}
			state.offlineNoticeVisible = true;
		} else {
			setConnection(true, 'Сервер подключён');
		}
		})();
		const currentPoll = state.polling;
		try {
			await currentPoll;
		} finally {
			if (state.polling === currentPoll) {
				state.polling = null;
			}
		}
	}

	function pollAgain() {
		window.setTimeout(async () => {
			await refreshData();
			pollAgain();
		}, 2000);
	}

	async function runButtonAction(button, action, successMessage) {
		if (button.disabled) return;
		button.disabled = true;
		try {
			await action();
			showNotice(successMessage);
			await refreshData();
		} catch (error) {
			showNotice(error.message || 'Не удалось выполнить запрос.', 'error');
			if (error.name === 'NetworkError') setConnection(false, 'Сервер недоступен');
		} finally {
			button.disabled = false;
		}
	}

	function changeDeviceState(id, enabled, button) {
		const action = enabled ? 'on' : 'off';
		return runButtonAction(button,
			() => postJson(`/api/devices/${encodeURIComponent(id)}/${action}`, {}),
			enabled ? 'Устройство включено.' : 'Устройство выключено.');
	}

	function changeScenarioState(id, enabled, button) {
		const action = enabled ? 'enable' : 'disable';
		return runButtonAction(button,
			() => postJson(`/api/scenarios/${encodeURIComponent(id)}/${action}`, {}),
			enabled ? 'Сценарий включён.' : 'Сценарий отключён.');
	}

	elements.deviceForm.addEventListener('submit', async event => {
		event.preventDefault();
		const button = elements.deviceForm.querySelector('button[type="submit"]');
		if (button.disabled) return;
		const form = new FormData(elements.deviceForm);
		button.disabled = true;
		try {
			await postJson('/api/devices', { name: String(form.get('name')).trim(), type: String(form.get('type')) });
			elements.deviceForm.reset();
			showNotice('Устройство добавлено.');
			await refreshData();
		} catch (error) {
			showNotice(error.message || 'Не удалось добавить устройство.', 'error');
			if (error.name === 'NetworkError') setConnection(false, 'Сервер недоступен');
		} finally {
			button.disabled = false;
		}
	});

	elements.sensorForm.addEventListener('submit', async event => {
		event.preventDefault();
		const button = elements.sensorForm.querySelector('button[type="submit"]');
		if (button.disabled) return;
		const form = new FormData(elements.sensorForm);
		button.disabled = true;
		try {
			await postJson('/api/sensors', { name: String(form.get('name')).trim(), type: String(form.get('type')) });
			elements.sensorForm.reset();
			showNotice('Датчик добавлен.');
			await refreshData();
		} catch (error) {
			showNotice(error.message || 'Не удалось добавить датчик.', 'error');
			if (error.name === 'NetworkError') setConnection(false, 'Сервер недоступен');
		} finally {
			button.disabled = false;
		}
	});

	elements.scenarioSensor.addEventListener('change', syncScenarioForm);
	elements.targetMode.addEventListener('change', syncScenarioForm);

	elements.scenarioForm.addEventListener('submit', async event => {
		event.preventDefault();
		if (elements.scenarioSubmit.disabled) return;
		const form = new FormData(elements.scenarioForm);
		const trigger = {
			sensor_id: String(form.get('sensor_id')),
			operator: String(form.get('operator'))
		};
		if (trigger.operator !== 'motion_detected') {
			const threshold = Number(form.get('value'));
			if (!Number.isFinite(threshold)) {
				showNotice('Укажите корректное числовое значение порога.', 'error');
				return;
			}
			trigger.value = threshold;
		}

		const action = { type: String(form.get('action_type')) };
		if (String(form.get('target_mode')) === 'id') {
			action.target_id = String(form.get('target_value'));
		} else {
			action.target_type = String(form.get('target_value'));
		}
		const scenario = {
			name: String(form.get('name')).trim(),
			enabled: true,
			trigger,
			action
		};
		const deviceState = String(form.get('device_state'));
		if (deviceState) scenario.condition = { device_state: deviceState };

		elements.scenarioSubmit.disabled = true;
		try {
			await postJson('/api/scenarios', scenario);
			elements.scenarioForm.reset();
			showNotice('Сценарий создан.');
			await refreshData();
		} catch (error) {
			showNotice(error.message || 'Не удалось создать сценарий.', 'error');
			if (error.name === 'NetworkError') setConnection(false, 'Сервер недоступен');
		} finally {
			syncScenarioForm();
		}
	});

	syncScenarioForm();
	refreshData().finally(pollAgain);
})();
