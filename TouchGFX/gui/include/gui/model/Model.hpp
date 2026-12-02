#ifndef MODEL_HPP
#define MODEL_HPP

class ModelListener;

class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }
    float changeThreshold(float delta);
    float getThreshold();

    void tick();
protected:
    ModelListener* modelListener;
};

#endif // MODEL_HPP
