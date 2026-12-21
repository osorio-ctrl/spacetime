from street import body
from head import head
from form import Model

for boy in (False,True):
    m=Model()
    skin='ce7156' if boy else 'ffd4b6'
    head(m,boy,skin)
    body(m,boy,skin)
    m.save('sol' if boy else 'luna')
