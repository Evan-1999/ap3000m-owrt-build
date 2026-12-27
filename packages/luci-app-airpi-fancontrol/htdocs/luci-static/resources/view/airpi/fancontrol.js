'use strict';
'require view';
'require form';
'require rpc';
'require poll';

/*
 * AirPi fan control LuCI view.
 * - Requires authenticated LuCI session (menu ACL), no unauthenticated
 *   endpoints (unlike the old Manper Lua plugin).
 * - All writes go through UCI form (CSRF token handled by LuCI) or the
 *   rpcd backend which strictly validates integer input.
 */

var callStatus = rpc.declare({
	object: 'airpi.fancontrol',
	method: 'status',
	expect: { '': {} }
});

return view.extend({
	load: function() {
		return callStatus().catch(function() { return {}; });
	},

	render: function(status) {
		var m, s, o;

		m = new form.Map('airpi-fancontrol', _('Fan Control'),
			_('Software-PWM fan control for AirPi AP3000M. ' +
			  'Current duty: %s / 255, CPU temperature: %s °C')
				.format(status.duty != null ? status.duty : '?',
					status.temp != null ? status.temp : '?'));

		s = m.section(form.NamedSection, 'main', 'fancontrol');
		s.anonymous = true;

		o = s.option(form.ListValue, 'mode', _('Mode'));
		o.value('auto', _('Automatic (temperature)'));
		o.value('manual', _('Manual duty'));

		o = s.option(form.Value, 'manual_duty', _('Manual duty (0-255)'));
		o.datatype = 'range(0,255)';
		o.depends('mode', 'manual');

		o = s.option(form.Value, 'interval', _('Poll interval (s)'));
		o.datatype = 'range(2,60)';

		o = s.option(form.Value, 'temp1', _('Threshold 1 (°C)'));
		o.datatype = 'range(0,120)';
		o = s.option(form.Value, 'duty0', _('Duty below threshold 1'));
		o.datatype = 'range(0,255)';
		o = s.option(form.Value, 'temp2', _('Threshold 2 (°C)'));
		o.datatype = 'range(0,120)';
		o = s.option(form.Value, 'duty1', _('Duty at threshold 1'));
		o.datatype = 'range(0,255)';
		o = s.option(form.Value, 'temp3', _('Threshold 3 (°C)'));
		o.datatype = 'range(0,120)';
		o = s.option(form.Value, 'duty2', _('Duty at threshold 2'));
		o.datatype = 'range(0,255)';
		o = s.option(form.Value, 'duty3', _('Duty at threshold 3 (full)'));
		o.datatype = 'range(0,255)';
		o = s.option(form.Value, 'hysteresis', _('Hysteresis (°C)'));
		o.datatype = 'range(0,20)';

		poll.add(function() {
			return callStatus().then(function(st) {
				var el = document.querySelector('.cbi-map-descr');
				if (el && st.duty != null)
					el.textContent = _('Current duty: %s / 255, CPU temperature: %s °C')
						.format(st.duty, st.temp);
			});
		}, 5);

		return m.render();
	}
});
