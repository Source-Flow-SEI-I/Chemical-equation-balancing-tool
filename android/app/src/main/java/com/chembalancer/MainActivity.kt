package com.chembalancer

import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Checkbox
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.Text
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.dynamicDarkColorScheme
import androidx.compose.material3.dynamicLightColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            BalancerTheme {
                BalancerScreen()
            }
        }
    }
}

// Material You (Monet): use wallpaper-derived dynamic colors on Android 12+,
// fall back to the default Material 3 palette on older devices.
@Composable
fun BalancerTheme(content: @Composable () -> Unit) {
    val dark = isSystemInDarkTheme()
    val context = LocalContext.current
    val scheme = when {
        Build.VERSION.SDK_INT >= Build.VERSION_CODES.S ->
            if (dark) dynamicDarkColorScheme(context) else dynamicLightColorScheme(context)
        else ->
            if (dark) darkColorScheme() else lightColorScheme()
    }
    MaterialTheme(colorScheme = scheme) { content() }
}

private val EXAMPLES = listOf(
    "H2 + O2 -> H2O",
    "Fe + O2 -> Fe2O3",
    "Ca(OH)2 + CO2 -> CaCO3 + H2O",
    "Al + H2SO4 -> Al2(SO4)3 + H2",
    "C2H5OH + O2 -> CO2",
    "H+ + OH- -> H2O",
    "MnO4^- + Fe^2+ + H+ -> Mn^2+ + Fe^3+",
)

@Composable
fun BalancerScreen() {
    var input by remember { mutableStateOf(EXAMPLES[0]) }
    var autoMode by remember { mutableStateOf(false) }
    var result by remember { mutableStateOf<String?>(null) }
    var error by remember { mutableStateOf<String?>(null) }

    fun doBalance() {
        val eq = input.trim()
        error = null
        result = null
        if (eq.isEmpty()) return
        try {
            val raw = if (autoMode) Balancer.nativeBalanceAuto(eq)
                      else Balancer.nativeBalance(eq)
            result = raw
        } catch (e: Exception) {
            error = e.message ?: "无法配平"
        }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        Text(
            "随心配",
            style = MaterialTheme.typography.headlineMedium,
            fontWeight = FontWeight.Bold
        )
        Text(
            "化学方程式配平器  ·  C++ (NDK/JNI) 内核  ·  Material 3 动态取色  ·  " +
                "箭头 ->  =  =>  ·  电荷: SO4^2- / H+ / OH-",
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )

        OutlinedTextField(
            value = input,
            onValueChange = { input = it },
            label = { Text("未配平方程式") },
            singleLine = true,
            modifier = Modifier.fillMaxWidth()
        )

        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Checkbox(checked = autoMode, onCheckedChange = { autoMode = it })
            Text(
                "自动配水与氢气（电中性）",
                style = MaterialTheme.typography.bodyMedium
            )
        }

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(onClick = { doBalance() }) { Text("配 平") }
            OutlinedButton(onClick = {
                input = ""; result = null; error = null
            }) { Text("清空") }
        }

        Card(modifier = Modifier.fillMaxWidth()) {
            Column(
                Modifier.padding(12.dp),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text("配平结果", style = MaterialTheme.typography.titleMedium)
                when {
                    result != null -> Text(
                        result!!,
                        style = MaterialTheme.typography.bodyLarge,
                        fontFamily = FontFamily.Monospace
                    )
                    error != null -> Text(
                        "无法配平: $error",
                        color = MaterialTheme.colorScheme.error
                    )
                    else -> Text(
                        "输入方程式并点击「配平」。",
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }
        }

        Text("示例", style = MaterialTheme.typography.titleMedium)
        EXAMPLES.forEach { example ->
            OutlinedButton(onClick = {
                input = example
                result = null
                error = null
            }) {
                Text(example, style = MaterialTheme.typography.bodySmall)
            }
            Spacer(Modifier.height(4.dp))
        }
    }
}
