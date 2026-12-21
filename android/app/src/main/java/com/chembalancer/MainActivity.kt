package com.chembalancer

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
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
import androidx.compose.material3.AssistChip
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            MaterialTheme {
                BalancerScreen()
            }
        }
    }
}

private val EXAMPLES = listOf(
    "H2 + O2 -> H2O",
    "Fe + O2 -> Fe2O3",
    "Ca(OH)2 + CO2 -> CaCO3 + H2O",
    "Al + H2SO4 -> Al2(SO4)3 + H2",
    "KMnO4 + HCl -> KCl + MnCl2 + H2O + Cl2",
    "C3H8 + O2 -> CO2 + H2O",
)

@Composable
fun BalancerScreen() {
    var input by remember { mutableStateOf(EXAMPLES[0]) }
    var result by remember { mutableStateOf<String?>(null) }
    var error by remember { mutableStateOf<String?>(null) }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp)
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        Text(
            "化学方程式配平器",
            style = MaterialTheme.typography.headlineMedium,
            fontWeight = FontWeight.Bold
        )
        Text(
            "核心: C++ (NDK/JNI)  ·  前端: Material 3  ·  箭头可用 ->  =  =>",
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

        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(
                onClick = {
                    error = null
                    result = null
                    try {
                        result = Balancer.nativeBalance(input.trim())
                    } catch (e: Exception) {
                        error = e.message ?: "无法配平"
                    }
                }
            ) {
                Text("配 平")
            }
            OutlinedButton(onClick = {
                input = ""
                result = null
                error = null
            }) {
                Text("清空")
            }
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
            AssistChip(
                onClick = {
                    input = example
                    result = null
                    error = null
                },
                label = {
                    Text(example, style = MaterialTheme.typography.bodySmall)
                }
            )
            Spacer(Modifier.height(4.dp))
        }
    }
}
