#include <iostream>
#include <vector>
#include "../source/Server.hpp"

class Util
{
public:
    // // 读文件
    // static void bool ReadFile()
    // // 写文件
    // static void bool WriteFile()
    // // url 编码
    // static std::string UrlEncode()
    // // url 解码
    // static std::string UrlDecode()
    // // 响应状态码 描述信息
    // static std::string StatuDesc()
    // // 文件后缀名 获取 mime
    // static stdLLstring ExMime()
    // // 判断文件是否是一个目录
    // static bool IsDirectory()
    // // 判断是否是一个普通文件
    // static bool IsRegular()
    // // http 请求的资源路径有效性判断
    // static bool VaildPath()
    
    // 字符串分割函数 **
    
    static size_t Split(const std::string &src, const std::string &sep
    , std::vector<std::string> *array)
    {
        // 返回子串的数量
        int offset = 0;
        // 思想就是 不断查找  find() 子串 和 offset 处开始向后查找, 返回出现的位置
        // 每次找的时候 从偏移量之后去找
    
        // abc,,,,def,

        while(offset < src.size())
        {
            size_t pos = src.find(sep, offset);
            if(pos == std::string::npos)
            {
                // 没找到 不用 分割了 从其实位置开始 都是子串
                array->push_back(src.substr(offset));
                return array->size();
            }
            
            // if(pos == src.size()) break;
            
            if(pos == offset) 
            {
                offset = pos + sep.size();
                continue;
            }
            array->push_back(src.substr(offset, pos - offset));
            offset = pos + sep.size(); // 注意 是 size 
            
            // 如果 , 是最后一个 怎么办? 进不来了
            // 测试 一下 试试看
            // 有 ,,,,, / 出现空的  截取的子串长度是 0, 完全没有必要当成一个子串
        }
        
        return array->size();
    }
};

int main()
{
    std::string str = "abc,,,bcd,,";
    std::vector<std::string> ret;

    Util::Split(str, ",", &ret);

    for(auto& s: ret) std::cout << "[" << s << "]" << std::endl;

    return 0;
}