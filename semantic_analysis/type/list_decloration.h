#include <string>
#include <vector>

/*
    There is 3 types of lists we can create 
    * int[]
    * float[]
    * boolean[]


    And the combinations are as follows:

    a: int[]
    a: int[] = int[1, 2, 3]
    volatile a: int[]
    volatile a: int[] = int[1, 2, 3]

    b: float[]
    b: float[] = float[1.0, 2.0, 3.0]
    volatile b: float[]
    volatile b: float[] = float[1.0, 2.0, 3.0]

    c: boolean[]
    c: boolean[] = boolean[true, false, true]
    volatile c: boolean[]
    volatile c: boolean[] = boolean[true, false, true]


*/  

struct ListDeclaration {
     private:
        std::string type;
        std::string name;
        std::vector<std::string> values;
        std::string valueType;
        bool is_volatile
     public:
        ListDeclaration(
            const std::string& type,
            const std::string& name,
            bool is_volatile
        );

    // Example: volatile a: int[] := int[1, 2, 3]
    ListDeclaration(
        const std::string& type,
        const std::string& name,
        const std::string& valueType,
        const std::vector<std::string>& values,
        bool is_volatile
    );

    void checkType();
    void checkValueType();

    
    

}