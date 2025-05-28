#define F_CPU 8000000UL
#include <avr/io.h>
#include <avr/power.h>
#include <util/delay.h>
#include <math.h>

// Buffer size constants
#define MAX_NUMBER_LENGTH 16
#define MAX_EXPR_LENGTH 32
#define MAX_DECIMAL_PLACES 4

#define LCD_C_P   PORTB
#define LCD_D_P   PORTA
#define LCD_C_DDR DDRB
#define LCD_D_DDR DDRA
#define EN 0
#define RW 1
#define RS 2

// Keypad configuration for Port D
#define KEYPAD_DDR  DDRD
#define KEYPAD_PORT PORTD
#define KEYPAD_PIN  PIND
// Rows on PD0-PD3, Columns on PD4-PD7
#define ROW_MASK    0x0F  // 0000 1111
#define COL_MASK    0xF0  // 1111 0000

char keypad[4][4] = {
	{'1','2','3','/'},
	{'4','5','6','*'},
	{'7','8','9','-'},
	{'C','0','=','+'}
};

// Configure internal oscillator
void init_oscillator() {
	// Set clock prescaler to 1 (no division)
	#if defined(CLKPR)
		CLKPR = (1<<CLKPCE);  // Enable prescaler change
		CLKPR = 0;            // Set prescaler to 1
	#endif
}

void enable(){
	_delay_us(2);
	LCD_C_P |=  (1 << EN);
	_delay_us(1);
	LCD_C_P &= ~(1 << EN);
	_delay_ms(2);
}

void SEND_C_D(unsigned char a, unsigned char b){
	if (b == 0) LCD_C_P &= ~(1 << RS);
	else         LCD_C_P |=  (1 << RS);
	LCD_C_P &= ~(1 << RW);

	LCD_D_P &= 0xF0;
	LCD_D_P |= (a >> 4);
	enable();
	LCD_D_P &= 0xF0;
	LCD_D_P |= (a & 0x0F);
	enable();
}

void LCD_X_Y(unsigned char x, unsigned char y){
	if (y == 0)      SEND_C_D(0x80 + x, 0);
	else if (y == 1) SEND_C_D(0xC0 + x, 0);
}

void SEND_D_ST(char* s){
	while (*s) {
		SEND_C_D(*s++, 1);
		_delay_ms(10);
	}
}

void LCD_INIT(){
	unsigned char com[] = {0x33,0x32,0x01,0x28,0x0C,0x06,0x80};
	for (unsigned char i=0; i<7; i++){
		SEND_C_D(com[i], 0);
		_delay_ms(10);
	}
}

void LCD_print_number(float num){
	int integer = (int)num;
	int decimal = (int)((num - integer) * pow(10, MAX_DECIMAL_PLACES));
	if (decimal < 0) decimal = -decimal;
	if (num < 0 && (int)num == 0) SEND_C_D('-',1);
	if (integer < 0) integer = -integer;

	char buf[MAX_NUMBER_LENGTH];
	int i=0;
	if (integer==0) {
		buf[i++] = '0';
	} else {
		char rev[10]; int j=0;
		while (integer) {
			rev[j++] = '0' + (integer % 10);
			integer /= 10;
		}
		while (j--) buf[i++] = rev[j];
	}
	buf[i++] = '.';
	for(int j = 0; j < MAX_DECIMAL_PLACES; j++) {
		buf[i++] = '0' + ((decimal / (int)pow(10, MAX_DECIMAL_PLACES-j-1)) % 10);
	}
	buf[i] = '\0';
	SEND_D_ST(buf);
}

char get_key(){
	for (int col=0; col<4; col++){
		KEYPAD_DDR = COL_MASK;  // Set columns as outputs
		KEYPAD_PORT = ~(1<<(col+4));  // Set active column low
		KEYPAD_DDR &= ~ROW_MASK;  // Set rows as inputs
		KEYPAD_PORT |= ROW_MASK;  // Enable pull-ups on rows
		_delay_ms(5);
		
		for (int row=0; row<4; row++){
			if (!(KEYPAD_PIN & (1<<row))){
				_delay_ms(20);
				while (!(KEYPAD_PIN & (1<<row)));
				return keypad[row][col];
			}
		}
	}
	return 0;
}

// parse float string (no libs)
float str_to_float(char* str){
	float res=0.0, dec=0.1;
	char isDec=0, neg=0;
	int i=0;
	if (str[0]=='-'){ neg=1; i++; }
	for (; str[i]; i++){
		if (str[i]=='.'){ isDec=1; continue; }
		if (str[i]>='0' && str[i]<='9'){
			if (!isDec) res = res*10 + (str[i]-'0');
			else        { res += (str[i]-'0')*dec; dec/=10; }
		}
	}
	return neg ? -res : res;
}

// read just a number, ending with '='
float read_number(){
	char buffer[MAX_NUMBER_LENGTH];
	int i = 0;
	char key;
	LCD_X_Y(0,1);
	while (1){
		key = get_key();
		if ((key>='0' && key<='9') || key=='.' || (key=='-' && i==0)){
			if (i < MAX_NUMBER_LENGTH-1){
				buffer[i++] = key;
				SEND_C_D(key,1);
			}
		}
		else if (key=='='){
			buffer[i] = '\0';
			float result = str_to_float(buffer);
			// Check for reasonable range
			if (result > 999999.0 || result < -999999.0) {
				SEND_C_D(0x01,0);
				SEND_D_ST("Error: Out of range");
				_delay_ms(1000);
				return 0.0;
			}
			return result;
		}
	}
}

// read A op B = into expr[]
void read_expression(char* expr){
	int pos=0;
	LCD_X_Y(0,1);
	while (1){
		char k = get_key();
		if (!k) continue;
		if (k=='C'){
			pos=0;
			LCD_X_Y(0,1);
			SEND_D_ST("                ");
			LCD_X_Y(0,1);
		}
		else if (k=='='){
			expr[pos] = '\0';
			break;
		}
		else if (pos<31){
			expr[pos++] = k;
			SEND_C_D(k,1);
		}
	}
}

// evaluate A op B from expr[]
float evaluate_expression(char* expr){
	char left[MAX_NUMBER_LENGTH]={0}, right[MAX_NUMBER_LENGTH]={0}, op=0;
	int i=0, li=0, ri=0;
	while (expr[i] && !(expr[i]=='+'||expr[i]=='-'||expr[i]=='*'||expr[i]=='/')){
		if (li < MAX_NUMBER_LENGTH-1) {
			left[li++] = expr[i++];
		} else {
			i++;
		}
	}
	left[li] = '\0';
	op = expr[i++];
	while (expr[i]){
		if (ri < MAX_NUMBER_LENGTH-1) {
			right[ri++] = expr[i++];
		} else {
			i++;
		}
	}
	right[ri] = '\0';
	float a = str_to_float(left);
	float b = str_to_float(right);
	
	// Check for reasonable range
	if (a > 999999.0 || a < -999999.0 || b > 999999.0 || b < -999999.0) {
		SEND_C_D(0x01,0);
		SEND_D_ST("Error: Out of range");
		_delay_ms(1000);
		return 0.0;
	}
	
	switch(op){
		case '+': return a+b;
		case '-': return a-b;
		case '*': return a*b;
		case '/': 
			if (b == 0) {
				SEND_C_D(0x01,0);
				SEND_D_ST("Error: Division by 0");
				_delay_ms(1000);
				return 0.0;
			}
			return a/b;
		default:  return 0;
	}
}

// wait until any key is pressed
void wait_key(){
	while (!get_key());
	_delay_ms(50);
}

void show_main_menu(){
	SEND_C_D(0x01,0);
	SEND_D_ST("1:Calc 2:Eqn");
}

void show_eqn_menu(){
	SEND_C_D(0x01,0);
	SEND_D_ST("1:Linear 2:Quad");
}

int main(){
	init_oscillator();  // Initialize oscillator first
	LCD_D_DDR |= 0x0F;
	LCD_C_DDR |= 0x07;
	KEYPAD_DDR = COL_MASK;  // Set columns as outputs
	KEYPAD_PORT = 0xFF;     // Set all pins high initially
	LCD_INIT();

	char key;
	char expr[32];
	float result;

	while (1){
		show_main_menu();
		while (!(key=get_key()));

		if (key=='1'){
			// Calculator mode: full expression
			SEND_C_D(0x01,0);
			SEND_D_ST("Expr:");
			read_expression(expr);

			SEND_C_D(0x01,0);
			SEND_D_ST("Result:");
			LCD_X_Y(0,1);
			result = evaluate_expression(expr);
			LCD_print_number(result);

			wait_key();
		}
		else if (key=='2'){
			show_eqn_menu();
			while (!(key=get_key()));

			if (key=='1'){
				// Linear: back to read_number
				SEND_C_D(0x01,0);
				SEND_D_ST("Enter A:");
				float A = read_number();

				SEND_C_D(0x01,0);
				SEND_D_ST("Enter B:");
				float B = read_number();

				SEND_C_D(0x01,0);
				SEND_D_ST("X = ");
				LCD_X_Y(4,1);
				if (A!=0) LCD_print_number(-B/A);
				else     SEND_D_ST("Err");
				wait_key();
			}
			else if (key=='2'){
				// Quadratic: back to read_number
				SEND_C_D(0x01,0);
				SEND_D_ST("Enter A:");
				float A = read_number();

				SEND_C_D(0x01,0);
				SEND_D_ST("Enter B:");
				float B = read_number();

				SEND_C_D(0x01,0);
				SEND_D_ST("Enter C:");
				float C = read_number();

				float D = B*B - 4*A*C;
				SEND_C_D(0x01,0);
				if (D>=0 && A!=0){
					float x1 = (-B + sqrt(D)) / (2*A);
					float x2 = (-B - sqrt(D)) / (2*A);
					SEND_D_ST("X1:"); LCD_print_number(x1);
					LCD_X_Y(0,1);
					SEND_D_ST("X2:"); LCD_print_number(x2);
					} else {
					SEND_D_ST("No Real Sol");
				}
				wait_key();
			}
		}
	}
	return 0;
}
