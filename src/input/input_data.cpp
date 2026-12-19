#include "input/input_data.hpp"

using namespace fluffy_fox;

i32 input::key_code_glfw_id(KeyCode key)
{
	return (i32)key;
}

i32 input::cursor_key_code_glfw_id(CursorKeyCode key)
{
	return (i32)key;
}

input::KeyCode input::key_code_from_glfw_id(i32 glfw_key)
{
	return (KeyCode)glfw_key;
}

input::CursorKeyCode input::cursor_key_code_from_glfw_id(i32 glfw_key)
{
	return (CursorKeyCode)glfw_key;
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
