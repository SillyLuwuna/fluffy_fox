#include "input/input_data.hpp"

using namespace fluffy_fox;

i32 input::key_code_glfw_id(KeyCode key)
{
	// switch (key)
	// {
	// 	case(KeyCode::space):
	// 		return GLFW_KEY_SPACE;
	// 	case(KeyCode::apostrophe):
	// 		return GLFW_KEY_APOSTROPHE;
	// 	case(KeyCode::comma):
	// 		return GLFW_KEY_COMMA;
	// 	case(KeyCode::minus):
	// 		return GLFW_KEY_MINUS;
	// 	case(KeyCode::period):
	// 		return GLFW_KEY_PERIOD;
	// 	case(KeyCode::slash):
	// 		return GLFW_KEY_SLASH;
	// 	case(KeyCode::n0):
	// 		return GLFW_KEY_0;
	// 	case(KeyCode::n1):
	// 		return GLFW_KEY_1;
	// 	case(KeyCode::n2):
	// 		return GLFW_KEY_2;
	// 	case(KeyCode::n3):
	// 		return GLFW_KEY_3;
	// 	case(KeyCode::n4):
	// 		return GLFW_KEY_4;
	// 	case(KeyCode::n5):
	// 		return GLFW_KEY_5;
	// 	case(KeyCode::n6):
	// 		return GLFW_KEY_6;
	// 	case(KeyCode::n7):
	// 		return GLFW_KEY_7;
	// 	case(KeyCode::n8):
	// 		return GLFW_KEY_8;
	// 	case(KeyCode::n9):
	// 		return GLFW_KEY_9;
	// 	case(KeyCode::semicolon):
	// 		return GLFW_KEY_SEMICOLON;
	// 	case(KeyCode::equal):
	// 		return GLFW_KEY_EQUAL;
	// 	case(KeyCode::a):
	// 		return GLFW_KEY_A;
	// 	case(KeyCode::b):
	// 		return GLFW_KEY_B;
	// 	case(KeyCode::c):
	// 		return GLFW_KEY_C;
	// 	case(KeyCode::d):
	// 		return GLFW_KEY_D;
	// 	case(KeyCode::e):
	// 		return GLFW_KEY_E;
	// 	case(KeyCode::f):
	// 		return GLFW_KEY_F;
	// 	case(KeyCode::g):
	// 		return GLFW_KEY_G;
	// 	case(KeyCode::h):
	// 		return GLFW_KEY_H;
	// 	case(KeyCode::i):
	// 		return GLFW_KEY_I;
	// 	case(KeyCode::j):
	// 		return GLFW_KEY_J;
	// 	case(KeyCode::k):
	// 		return GLFW_KEY_K;
	// 	case(KeyCode::l):
	// 		return GLFW_KEY_L;
	// 	case(KeyCode::m):
	// 		return GLFW_KEY_M;
	// 	case(KeyCode::n):
	// 		return GLFW_KEY_N;
	// 	case(KeyCode::o):
	// 		return GLFW_KEY_O;
	// 	case(KeyCode::p):
	// 		return GLFW_KEY_P;
	// 	case(KeyCode::q):
	// 		return GLFW_KEY_Q;
	// 	case(KeyCode::r):
	// 		return GLFW_KEY_R;
	// 	case(KeyCode::s):
	// 		return GLFW_KEY_S;
	// 	case(KeyCode::t):
	// 		return GLFW_KEY_T;
	// 	case(KeyCode::u):
	// 		return GLFW_KEY_U;
	// 	case(KeyCode::v):
	// 		return GLFW_KEY_V;
	// 	case(KeyCode::w):
	// 		return GLFW_KEY_W;
	// 	case(KeyCode::x):
	// 		return GLFW_KEY_X;
	// 	case(KeyCode::y):
	// 		return GLFW_KEY_Y;
	// 	case(KeyCode::z):
	// 		return GLFW_KEY_Z;
	// 	case(KeyCode::left_bracket):
	// 		return GLFW_KEY_LEFT_BRACKET;
	// 	case(KeyCode::backslash):
	// 		return GLFW_KEY_BACKSLASH;
	// 	case(KeyCode::right_bracket):
	// 		return GLFW_KEY_RIGHT_BRACKET;
	// 	case(KeyCode::grave_accent):
	// 		return GLFW_KEY_GRAVE_ACCENT;
	// 	case(KeyCode::world_1):
	// 		return GLFW_KEY_WORLD_1;
	// 	case(KeyCode::world_2):
	// 		return GLFW_KEY_WORLD_2;
	// 	case(KeyCode::escape):
	// 		return GLFW_KEY_ESCAPE;
	// 	case(KeyCode::enter):
	// 		return GLFW_KEY_ENTER;
	// 	case(KeyCode::tab):
	// 		return GLFW_KEY_TAB;
	// 	case(KeyCode::backspace):
	// 		return GLFW_KEY_BACKSPACE;
	// 	case(KeyCode::insert):
	// 		return GLFW_KEY_INSERT;
	// 	case(KeyCode::del):
	// 		return GLFW_KEY_DELETE;
	// 	case(KeyCode::right):
	// 		return GLFW_KEY_RIGHT;
	// 	case(KeyCode::left):
	// 		return GLFW_KEY_LEFT;
	// 	case(KeyCode::down):
	// 		return GLFW_KEY_DOWN;
	// 	case(KeyCode::up):
	// 		return GLFW_KEY_UP;
	// 	case(KeyCode::page_up):
	// 		return GLFW_KEY_PAGE_UP;
	// 	case(KeyCode::page_down):
	// 		return GLFW_KEY_PAGE_DOWN;
	// 	case(KeyCode::home):
	// 		return GLFW_KEY_HOME;
	// 	case(KeyCode::end):
	// 		return GLFW_KEY_END;
	// 	case(KeyCode::caps_lock):
	// 		return GLFW_KEY_CAPS_LOCK;
	// 	case(KeyCode::scroll_lock):
	// 		return GLFW_KEY_SCROLL_LOCK;
	// 	case(KeyCode::num_lock):
	// 		return GLFW_KEY_NUM_LOCK;
	// 	case(KeyCode::print_screen):
	// 		return GLFW_KEY_PRINT_SCREEN;
	// 	case(KeyCode::pause):
	// 		return GLFW_KEY_PAUSE;
	// 	case(KeyCode::f1):
	// 		return GLFW_KEY_F1;
	// 	case(KeyCode::f2):
	// 		return GLFW_KEY_F2;
	// 	case(KeyCode::f3):
	// 		return GLFW_KEY_F3;
	// 	case(KeyCode::f4):
	// 		return GLFW_KEY_F4;
	// 	case(KeyCode::f5):
	// 		return GLFW_KEY_F5;
	// 	case(KeyCode::f6):
	// 		return GLFW_KEY_F6;
	// 	case(KeyCode::f7):
	// 		return GLFW_KEY_F7;
	// 	case(KeyCode::f8):
	// 		return GLFW_KEY_F8;
	// 	case(KeyCode::f9):
	// 		return GLFW_KEY_F9;
	// 	case(KeyCode::f10):
	// 		return GLFW_KEY_F10;
	// 	case(KeyCode::f11):
	// 		return GLFW_KEY_F11;
	// 	case(KeyCode::f12):
	// 		return GLFW_KEY_F12;
	// 	case(KeyCode::f13):
	// 		return GLFW_KEY_F13;
	// 	case(KeyCode::f14):
	// 		return GLFW_KEY_F14;
	// 	case(KeyCode::f15):
	// 		return GLFW_KEY_F15;
	// 	case(KeyCode::f16):
	// 		return GLFW_KEY_F16;
	// 	case(KeyCode::f17):
	// 		return GLFW_KEY_F17;
	// 	case(KeyCode::f18):
	// 		return GLFW_KEY_F18;
	// 	case(KeyCode::f19):
	// 		return GLFW_KEY_F19;
	// 	case(KeyCode::f20):
	// 		return GLFW_KEY_F20;
	// 	case(KeyCode::f21):
	// 		return GLFW_KEY_F21;
	// 	case(KeyCode::f22):
	// 		return GLFW_KEY_F22;
	// 	case(KeyCode::f23):
	// 		return GLFW_KEY_F23;
	// 	case(KeyCode::f24):
	// 		return GLFW_KEY_F24;
	// 	case(KeyCode::f25):
	// 		return GLFW_KEY_F25;
	// 	case(KeyCode::kp_0):
	// 		return GLFW_KEY_KP_0;
	// 	case(KeyCode::kp_1):
	// 		return GLFW_KEY_KP_1;
	// 	case(KeyCode::kp_2):
	// 		return GLFW_KEY_KP_2;
	// 	case(KeyCode::kp_3):
	// 		return GLFW_KEY_KP_3;
	// 	case(KeyCode::kp_4):
	// 		return GLFW_KEY_KP_4;
	// 	case(KeyCode::kp_5):
	// 		return GLFW_KEY_KP_5;
	// 	case(KeyCode::kp_6):
	// 		return GLFW_KEY_KP_6;
	// 	case(KeyCode::kp_7):
	// 		return GLFW_KEY_KP_7;
	// 	case(KeyCode::kp_8):
	// 		return GLFW_KEY_KP_8;
	// 	case(KeyCode::kp_9):
	// 		return GLFW_KEY_KP_9;
	// 	case(KeyCode::kp_decimal):
	// 		return GLFW_KEY_KP_DECIMAL;
	// 	case(KeyCode::kp_divide):
	// 		return GLFW_KEY_KP_DIVIDE;
	// 	case(KeyCode::kp_multiply):
	// 		return GLFW_KEY_KP_MULTIPLY;
	// 	case(KeyCode::kp_subtract):
	// 		return GLFW_KEY_KP_SUBTRACT;
	// 	case(KeyCode::kp_add):
	// 		return GLFW_KEY_KP_ADD;
	// 	case(KeyCode::kp_enter):
	// 		return GLFW_KEY_KP_ENTER;
	// 	case(KeyCode::kp_equal):
	// 		return GLFW_KEY_KP_EQUAL;
	// 	case(KeyCode::left_shift):
	// 		return GLFW_KEY_LEFT_SHIFT;
	// 	case(KeyCode::left_control):
	// 		return GLFW_KEY_LEFT_CONTROL;
	// 	case(KeyCode::left_alt):
	// 		return GLFW_KEY_LEFT_ALT;
	// 	case(KeyCode::left_super):
	// 		return GLFW_KEY_LEFT_SUPER;
	// 	case(KeyCode::right_shift):
	// 		return GLFW_KEY_RIGHT_SHIFT;
	// 	case(KeyCode::right_control):
	// 		return GLFW_KEY_RIGHT_CONTROL;
	// 	case(KeyCode::right_alt):
	// 		return GLFW_KEY_RIGHT_ALT;
	// 	case(KeyCode::right_super):
	// 		return GLFW_KEY_RIGHT_SUPER;
	// 	case(KeyCode::menu):
	// 		return GLFW_KEY_MENU;
	// }
	return (i32)key;
}

i32 input::cursor_key_code_glfw_id(CursorKeyCode key)
{
	// switch (key)
	// {
	// 	case(CursorKeyCode::LEFT):
	// 		return GLFW_MOUSE_BUTTON_LEFT;
	// 	case(CursorKeyCode::RIGHT):
	// 		return GLFW_MOUSE_BUTTON_RIGHT;
	// 	case(CursorKeyCode::MIDDLE):
	// 		return GLFW_MOUSE_BUTTON_MIDDLE;
	// 	case(CursorKeyCode::m4):
	// 		return GLFW_MOUSE_BUTTON_4;
	// 	case(CursorKeyCode::m5):
	// 		return GLFW_MOUSE_BUTTON_5;
	// 	case(CursorKeyCode::m6):
	// 		return GLFW_MOUSE_BUTTON_6;
	// 	case(CursorKeyCode::m7):
	// 		return GLFW_MOUSE_BUTTON_7;
	// 	case(CursorKeyCode::m8):
	// 		return GLFW_MOUSE_BUTTON_8;
	// };
	return (i32)key;
}

const char* input::key_code_name(KeyCode key)
{
	switch (key)
	{
		case(KeyCode::space):
			return "space";
		case(KeyCode::apostrophe):
			return "apostrophe";
		case(KeyCode::comma):
			return "comma";
		case(KeyCode::minus):
			return "minus";
		case(KeyCode::period):
			return "period";
		case(KeyCode::slash):
			return "slash";
		case(KeyCode::n0):
			return "0";
		case(KeyCode::n1):
			return "1";
		case(KeyCode::n2):
			return "2";
		case(KeyCode::n3):
			return "3";
		case(KeyCode::n4):
			return "4";
		case(KeyCode::n5):
			return "5";
		case(KeyCode::n6):
			return "6";
		case(KeyCode::n7):
			return "7";
		case(KeyCode::n8):
			return "8";
		case(KeyCode::n9):
			return "9";
		case(KeyCode::semicolon):
			return "semicolon";
		case(KeyCode::equal):
			return "equal";
		case(KeyCode::a):
			return "a";
		case(KeyCode::b):
			return "b";
		case(KeyCode::c):
			return "c";
		case(KeyCode::d):
			return "d";
		case(KeyCode::e):
			return "e";
		case(KeyCode::f):
			return "f";
		case(KeyCode::g):
			return "g";
		case(KeyCode::h):
			return "h";
		case(KeyCode::i):
			return "i";
		case(KeyCode::j):
			return "j";
		case(KeyCode::k):
			return "k";
		case(KeyCode::l):
			return "l";
		case(KeyCode::m):
			return "m";
		case(KeyCode::n):
			return "n";
		case(KeyCode::o):
			return "o";
		case(KeyCode::p):
			return "p";
		case(KeyCode::q):
			return "q";
		case(KeyCode::r):
			return "r";
		case(KeyCode::s):
			return "s";
		case(KeyCode::t):
			return "t";
		case(KeyCode::u):
			return "u";
		case(KeyCode::v):
			return "v";
		case(KeyCode::w):
			return "w";
		case(KeyCode::x):
			return "x";
		case(KeyCode::y):
			return "y";
		case(KeyCode::z):
			return "z";
		case(KeyCode::left_bracket):
			return "left bracket";
		case(KeyCode::backslash):
			return "backslash";
		case(KeyCode::right_bracket):
			return "right bracket";
		case(KeyCode::grave_accent):
			return "grave accent";
		case(KeyCode::world_1):
			return "world 1";
		case(KeyCode::world_2):
			return "world 2";
		case(KeyCode::escape):
			return "escape";
		case(KeyCode::enter):
			return "enter";
		case(KeyCode::tab):
			return "tab";
		case(KeyCode::backspace):
			return "backspace";
		case(KeyCode::insert):
			return "insert";
		case(KeyCode::del):
			return "del";
		case(KeyCode::right):
			return "right";
		case(KeyCode::left):
			return "left";
		case(KeyCode::down):
			return "down";
		case(KeyCode::up):
			return "up";
		case(KeyCode::page_up):
			return "page up";
		case(KeyCode::page_down):
			return "page down";
		case(KeyCode::home):
			return "home";
		case(KeyCode::end):
			return "end";
		case(KeyCode::caps_lock):
			return "caps lock";
		case(KeyCode::scroll_lock):
			return "scroll lock";
		case(KeyCode::num_lock):
			return "num lock";
		case(KeyCode::print_screen):
			return "print screen";
		case(KeyCode::pause):
			return "pause";
		case(KeyCode::f1):
			return "f1";
		case(KeyCode::f2):
			return "f2";
		case(KeyCode::f3):
			return "f3";
		case(KeyCode::f4):
			return "f4";
		case(KeyCode::f5):
			return "f5";
		case(KeyCode::f6):
			return "f6";
		case(KeyCode::f7):
			return "f7";
		case(KeyCode::f8):
			return "f8";
		case(KeyCode::f9):
			return "f9";
		case(KeyCode::f10):
			return "f10";
		case(KeyCode::f11):
			return "f11";
		case(KeyCode::f12):
			return "f12";
		case(KeyCode::f13):
			return "f13";
		case(KeyCode::f14):
			return "f14";
		case(KeyCode::f15):
			return "f15";
		case(KeyCode::f16):
			return "f16";
		case(KeyCode::f17):
			return "f17";
		case(KeyCode::f18):
			return "f18";
		case(KeyCode::f19):
			return "f19";
		case(KeyCode::f20):
			return "f20";
		case(KeyCode::f21):
			return "f21";
		case(KeyCode::f22):
			return "f22";
		case(KeyCode::f23):
			return "f23";
		case(KeyCode::f24):
			return "f24";
		case(KeyCode::f25):
			return "f25";
		case(KeyCode::kp_0):
			return "keypad 0";
		case(KeyCode::kp_1):
			return "keypad 1";
		case(KeyCode::kp_2):
			return "keypad 2";
		case(KeyCode::kp_3):
			return "keypad 3";
		case(KeyCode::kp_4):
			return "keypad 4";
		case(KeyCode::kp_5):
			return "keypad 5";
		case(KeyCode::kp_6):
			return "keypad 6";
		case(KeyCode::kp_7):
			return "keypad 7";
		case(KeyCode::kp_8):
			return "keypad 8";
		case(KeyCode::kp_9):
			return "keypad 9";
		case(KeyCode::kp_decimal):
			return "keypad decimal";
		case(KeyCode::kp_divide):
			return "keypad divide";
		case(KeyCode::kp_multiply):
			return "keypad multiply";
		case(KeyCode::kp_subtract):
			return "keypad subtract";
		case(KeyCode::kp_add):
			return "keypad add";
		case(KeyCode::kp_enter):
			return "keypad enter";
		case(KeyCode::kp_equal):
			return "keypad equal";
		case(KeyCode::left_shift):
			return "left shift";
		case(KeyCode::left_control):
			return "left control";
		case(KeyCode::left_alt):
			return "left alt";
		case(KeyCode::left_super):
			return "left super";
		case(KeyCode::right_shift):
			return "right shift";
		case(KeyCode::right_control):
			return "right control";
		case(KeyCode::right_alt):
			return "right alt";
		case(KeyCode::right_super):
			return "right super";
		case(KeyCode::menu):
			return "menu";
		case(KeyCode::unknown):
			return "unknown";
	}

	return "unknown";
}

const char* input::cursor_key_code_name(CursorKeyCode key)
{
	switch (key)
	{
		case(CursorKeyCode::left):
			return "left";
		case(CursorKeyCode::right):
			return "right";
		case(CursorKeyCode::middle):
			return "middle";
		case(CursorKeyCode::m4):
			return "mouse 4";
		case(CursorKeyCode::m5):
			return "mouse 5";
		case(CursorKeyCode::m6):
			return "mouse 6";
		case(CursorKeyCode::m7):
			return "mouse 7";
		case(CursorKeyCode::m8):
			return "mouse 8";
		case(CursorKeyCode::unknown):
			return "unknown";
	};

	return "unknown";
}

input::KeyCode input::key_code_from_glfw_id(i32 glfw_key)
{
	return (KeyCode)glfw_key;
}

input::CursorKeyCode input::cursor_key_code_from_glfw_id(i32 glfw_key)
{
	return (CursorKeyCode)glfw_key;
}
